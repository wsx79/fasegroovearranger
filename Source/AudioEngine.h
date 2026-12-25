// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "core/Project.h"
#include "Sampler.h"
#include "ChannelStrip.h"
#include "LoudnessMeter.h"
#include "OfflineExport.h"
#include "SamplePitchMonitor.h"
#include "MixerBuses.h"
#include "MidiRecording.h"
#include "AudioTake.h"
#include "HostedMidiState.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include "../ThirdParty/fasegroovepiano/Source/GuideVoice.h"
#include "../ThirdParty/fasegroovedrums/Source/GuideDrums.h"
#include "../ThirdParty/fasegrooveguitar/Source/GuideGuitar.h"
#include "../ThirdParty/fasegroovelead/Source/GuideLead.h"
#include <atomic>
#include <limits>
#include <optional>
#include <juce_dsp/juce_dsp.h>
namespace fga {
static_assert(std::atomic<bool>::is_always_lock_free&&std::atomic<double>::is_always_lock_free,"Audio callback atomics require a lock-free 64-bit target");
// Everything the audio thread plays, built on the message thread and handed over without a
// lock (see Handoff). Schedules and automation are read in place: the audio thread never
// copies, allocates or frees them.
struct TrackMix {
    std::uint64_t session=0;
    VolumeAutomation volume,panAutomation;
    std::vector<ParameterAutomation> parameters; // copied on the message thread, only read by the audio thread
    double gain=.75,pan=0,tone=.5,reverb=.12,chorus=0,pump=0,pumpRelease=.2;
    bool sub=false;   // a sub-bass part: low-passed and summed to mono
    SamplerSettings sampler;int sampleRoot=60;EqSettings eq;
    std::array<int,maxTrackEffects> effectOrder{};std::array<bool,maxTrackEffects> effectBypass{};int effectCount=0;
    int group=-1;std::array<double,2> sends{};
    bool mute=false,solo=false;
    int sound=0,pumpRate=0,pumpSource=0,drumNote=36;
    std::array<float,fgg::numLanes> laneVolume{};
    std::array<bool,fgg::numLanes> laneMute{};
};
struct FrozenAudio {std::shared_ptr<const SampleAsset> asset;double rate=44100,bpm=120,gain=1;std::uint64_t session=0;};
struct MixState { std::array<TrackMix,engineTrackCount> tracks;std::array<BusSettings,4> buses=defaultBuses(); VolumeAutomation masterAutomation,tempoAutomation; double master=.8,tempo=122; bool returnChains=false; };
// The built-in guide sounds of each track (piano/bass, strings, guitar, drums).
inline int builtInSoundCount(int track){return track==2?1:(track<2||isManualTrack(track))?numGuideSounds:4;}
inline juce::String builtInSoundName(int track,int sound){return track==2?juce::String("String ensemble"):(track<2||isManualTrack(track))?juce::String(guideSoundName(sound)):track==3?juce::String(GuideGuitar::toneName(sound)):track==leadTrack?juce::String(GuideLead::toneName(sound)):juce::String(GuideDrums::kitName(sound));}
struct ScheduleState {
    std::array<std::vector<TimedEvent>,engineTrackCount> schedules;
    std::array<std::uint64_t,engineTrackCount> hashes{}; // which tracks changed since the last state
    double length=0,loopFrom=0,loopTo=0;
    bool looping=false;
};
// Single-producer/single-consumer swap: post() on a non-audio thread, adopt() on the audio
// thread. The state replaced on the audio thread is parked in `retired` and freed by the
// next post()/collect() on the posting side, so the audio thread never deletes anything.
template<class T> struct Handoff {
    std::atomic<T*> pending{nullptr},retired{nullptr};
    T* current=nullptr; // owned by the audio side
    ~Handoff(){delete pending.load();delete retired.load();delete current;}
    void post(std::unique_ptr<T> next){collect();delete pending.exchange(next.release());}
    void collect(){delete retired.exchange(nullptr);}
    // Migrate every borrowed reference before publishing the old state for deletion.
    // The producer may collect immediately after the store to retired.
    template<class Migrate> T* adopt(Migrate migrate){if(retired.load()!=nullptr)return nullptr;T* next=pending.exchange(nullptr);if(next==nullptr)return nullptr;T* old=current;current=next;migrate(*next);retired.store(old);return next;}
    T* adopt(){return adopt([](const T&){});}
};
// Keeps the family renderer's vector interface, but its audio producer cannot grow it.
template<class Event> class RealtimeEvents : public std::vector<Event> {
public:
    static constexpr size_t limit=16384;bool dropped=false;
    void prepare(){std::vector<Event>::reserve(limit);}
    void push_back(Event event)noexcept{if(this->size()<limit&&this->size()<this->capacity())std::vector<Event>::push_back(event);else dropped=true;}
    void clear()noexcept{std::vector<Event>::clear();dropped=false;}
};
struct Instrument {
    explicit Instrument(int track);
    void prepare(double rate,int block);
    void reset();
    void releaseVoices();
    int kind;
    std::atomic<float> tone{.5f}, sound{0};
    juce::Synthesiser synth;                    // built-in guide voices (tracks 0-2)
    std::unique_ptr<juce::Synthesiser> sampler; // user sample: built off the audio thread, swapped in
    juce::Reverb reverb;
    juce::dsp::StateVariableTPTFilter<float> bassLowPass;
    juce::dsp::Chorus<float> chorus;
    double pump=0,pumpRelease=.2;int pumpRate=0,pumpSource=0;
    GuideDrums drums;
    GuideGuitar guitar;
    GuideLead lead;
    DrumSamples drumSamples;
    std::array<int,fgd::numLanes> drumNotes{};
    std::array<float,fgd::numLanes> drumLevels{};
    std::array<float,fgg::numLanes> guitarLevels{};
    std::array<bool,fgg::numLanes> guitarMuted{};
    RealtimeEvents<GuideGuitar::Event> guitarEvents;
    RealtimeEvents<GuideLead::Event> leadEvents;
    juce::AudioBuffer<float> scratch,automationBlock;
    juce::MidiBuffer midi,effectMidi,chainMidi,automationMidi;
    juce::MidiBuffer recoveryMidi;
    std::array<HostedMidiState,maxTrackEffects+1> hostedMidi;
    struct HostedEffect {std::unique_ptr<juce::AudioPluginInstance> plugin;juce::PluginDescription description;};
    std::unique_ptr<juce::AudioPluginInstance> plugin;
    std::array<HostedEffect,maxTrackEffects> effects;
    std::array<int,maxTrackEffects> effectOrder{};std::array<bool,maxTrackEffects> effectBypass{};int effectCount=0;
    const TrackMix* controls=nullptr;
    bool soundAutomated=false;
    double reverbLevel=0,chorusLevel=0;int reverbFade=0,chorusFade=0;   // samples still to process after the level reached zero   // the guide reverb and chorus as they play now (knob or automation)
    juce::PluginDescription pluginDescription; // as loaded: re-creates them for a private export
    const std::vector<TimedEvent>* schedule=nullptr; // inside the adopted ScheduleState
    const VolumeAutomation* volume=nullptr;         // inside the adopted MixState
    const VolumeAutomation* panAutomation=nullptr;  // inside the adopted MixState
    const std::vector<ParameterAutomation>* parameters=nullptr; // inside the adopted MixState
    std::array<float,maxParameterLanes> parameterSent{}; // last value set on each lane's parameter (-1: none yet)
    std::vector<float> volumeGains,panLeft,panRight;
    juce::SmoothedValue<float> baseGain;            // gain * master: the pan automation applies its own pan law
    double gain=.75,pan=0;ChannelStrip strip;bool frozenActive=false;std::array<bool,128> timelineCC{};bool timelineWheel=false;std::array<bool,maxTrackEffects+1> freezePaused{};
    juce::SmoothedValue<float> leftGain,rightGain;
    std::vector<float> mixScratch;   // one channel of the track after gain/pan, handed to the bus graph as a block
    bool mute=false,solo=false;
    int group=-1;std::array<double,2> sends{};
    int mode=0; // 0 original guide, 1 user sampler, 2 user plugin, 3 missing instrument (silence)
    std::size_t cursor=0;
    int outputs=2; // channels the instrument writes: a mono plugin feeds both sides
    // Notes sent and not yet released: explicit note-offs on stop/seek/loop (many plugins
    // ignore All Notes Off), and edits while playing touch only the notes that changed.
    std::array<bool,128> sounding{};
    std::array<double,128> soundingStart{};
    std::array<int,128> soundingVelocity{};
    std::array<std::array<double,3>,128> soundingRegion{}; // source identity for edits while playing
    bool resync=false;
    std::uint64_t noteOns=0; // diagnostics and tests
    // Plugin delay compensation: every track is delayed to line up with the slowest one.
    // Storage is reserved on source installation, never on the audio thread.
    static constexpr int maxDelay=1<<18;
    DelayPublication delayLine;
    PublishedAudio* boundDelay=nullptr; // audio thread only
    int delayWrite=0,delayValid=0,latency=0,delay=0;
    void flushDelay(){delayWrite=delayValid=0;delayUsed=false;}
    bool delayUsed=false;
    std::array<std::array<float,2>,maxTrackEffects+1> hostedTail{};
    std::array<bool,maxTrackEffects+1> hostedPaused{};
    std::array<int,maxTrackEffects> effectInputs{},effectOutputs{};
    void adoptChannels(int block); // after a plugin/effect swap: channel count and scratch size
    void applyDelay(juce::AudioBuffer<float>&,int count);
};
// A file being auditioned by the sample browser: decoded off the audio thread, then handed over.
struct PreviewClip {
    juce::AudioBuffer<float> audio;
    double rate=44100,position=0;std::unique_ptr<SampleSynth> synced;SamplerSettings syncSettings;juce::AudioBuffer<float> scratch;juce::MidiBuffer midi;int root=60,sourceKey=-1;bool started=false;
};
// Private sampler for isolated Studio audition; built and destroyed off the audio thread.
struct SampleAudition {
    std::unique_ptr<SampleSynth> synth;
    SamplerSettings settings;
    juce::AudioBuffer<float> buffer{2,512};
    juce::MidiBuffer midi;
    int track=0,note=60,seenRoot=-1;
    double seenTempo=-1;
    void* source=nullptr;
    bool started=false;
};
class AudioEngine : public juce::AudioIODeviceCallback, public juce::AudioPlayHead {
public:
    AudioEngine();
    struct Offline {};
    explicit AudioEngine(Offline); // no audio device: a private copy used to render exports
    ~AudioEngine() override;
    // Message thread: a copy of the current instruments (samples shared, plugins re-created from
    // their state) that renders exports independently. State capture briefly quiesces this engine. nullptr when a plugin
    // cannot be duplicated: exportAudio on this engine is then the fallback.
    std::unique_ptr<AudioEngine> offlineCopy(int onlyTrack=-1);
    // Sample browser audition, mixed after the master and independent of the transport.
    void startPreview(juce::AudioBuffer<float>&& audio,double rate,double sourceBpm=0,int sourceMidi=-1);
    double previewTempo()const{return tempo.load();}
    std::atomic<int> previewKey{0};LoudnessMeter loudness;
    void stopPreview();
    void freezeTrack(int,const juce::File&,double bpm,std::uint64_t session,double gain=1);
    void freezeTrack(int,std::shared_ptr<const SampleAsset>,double bpm,std::uint64_t session,double gain=1);
    void unfreezeTrack(int);
    // A deleted handwritten track: the instruments (sample, plugin, effects) of the tracks after it
    // move down one slot as loaded, so nothing is reloaded; the freed last slot returns to internal.
    void removeTrackSlot(int track);
    void invalidateFrozenTempo(double bpm){for(int i=0;i<maxTracks;++i)if(frozenFlags[(size_t)i]&&std::abs(frozenTempo[(size_t)i]-bpm)>1e-6)unfreezeTrack(i);}
    std::array<double,maxTracks> frozenTempo{};
    bool trackFrozen(int track)const{return track>=0&&track<maxTracks&&frozenFlags[(size_t)track].load();}
    std::array<Handoff<FrozenAudio>,maxTracks> frozenAudio;std::array<std::atomic<bool>,maxTracks> frozenFlags{};
    bool isPreviewing() const {return previewing.load();}
    std::uint64_t previewSerial()const{return previewGeneration.load();} // audition ownership, control thread
    bool isMonitoring()const{return capture.monitor.load();}
    void monitorSamplePitch(int track,bool restart=false){pitchMonitor.select(track,restart);}
    SamplePitchReading samplePitch(){return pitchMonitor.poll();}
    bool startSampleAudition(int track,bool repeat);
    void stopSampleAudition(){auditioning=false;}
    void setSampleAuditionLoop(bool repeat){auditionLoop=repeat;}
    bool isSampleAuditioning()const{return auditioning.load();}
    int sampleAuditionNote(int track)const{return auditioning&&auditionTrack==track?auditionNote.load():-1;}
    juce::AudioDeviceManager devices;
    juce::AudioPluginFormatManager formats;
    // publish/updateMix never take the engine lock: playback keeps running while editing.
    // `normalised`: the caller has just normalised the project, so it is used as is (no copy).
    // onlyTrack: only that track's notes changed since the last normalised publish.
    void publish(const Project&,bool normalised=false,int onlyTrack=-1);
    int publishedLockMutes=0;   // message thread: bass (1) and kick (2) mutes of the bass schedule last published
    void updateMix(const Project&);
    void collectGarbage(){if(delayStorageNeeded.exchange(false)){const EngineControlLock lock(*this);prepareDelayLines();}for(auto& instrument:instruments)instrument->delayLine.collect();busGraph.collectRetired();for(auto& cache:frozenAudio)cache.collect();schedules.collect();mixes.collect();previews.collect();}
    // Message thread: notify plugin editors of parameter automation queued by the audio thread.
    void flushParameterNotifications();
    // Meter uses MIDI quarter-note units, including non-quarter-note denominators.
    void setTimeSignature(int numerator,int denominator);
    bool latencyIsLimited()const{return latencyLimited.load();}
    int latencySamples()const{return reportedLatency.load();}
    int latencyCapacity()const{return Instrument::maxDelay-1;}
    void setMetronome(bool on){metronome=on;}
    bool metronomeOn() const {return metronome.load();}
    void play(bool);
    void stop();
    void seek(double beat);
    void setLoop(bool enabled,double from,double to);
    bool isExporting()const{return exporting.load();}
    bool isPlaying() const {return playing.load();}
    void playClip(int track,double from,double to);
    void playSelectedNotes(int track,const std::vector<Note>& notes,double clipStart,bool repeat,bool restart=true);
    bool isSelectedNotePlayback()const{return playing.load()&&selectedNoteTrack>=0;}
    bool isClipPlaying()const{return playing.load()&&clipPlaybackTrack.load()>=0;}
    double position() const {return currentBeat.load();}
    float level(int track) const {return meters[(size_t)track].load();}
    float masterLevel() const {return masterMeter.load();}
    // Real-time spectrum tap for the graphical EQ (pre/post strip processing).
    void setSpectrumTrack(int track){spectrumTrack.store(track,std::memory_order_release);}
    void readSpectrum(int track,std::vector<float>& pre,std::vector<float>& post,int count,bool stereo=false) const;
    double spectrumSampleRate()const{return positionRate.load(std::memory_order_acquire);}
    std::uint32_t spectrumRevision()const{return spectrumStorage->write.load(std::memory_order_acquire);}
    float cpuLoad() const {return cpuLoadPct.load(std::memory_order_relaxed);}
    // Per side (0 left, 1 right) peaks of the last block, for the stereo meters.
    float level(int track,int side) const {return sideMeters[(size_t)track][(size_t)(side&1)].load();}
    float busReduction(int bus)const{return busGraph.reduction(bus);}
    float busLevel(int bus)const{return busGraph.level(bus);}
    float masterLevel(int side) const {return masterSides[(size_t)(side&1)].load();}
    bool hasClipped() const {return masterClip.load();}
    void clearClipping(){masterClip=false;}
    bool trackClipped(int track) const {return track>=0&&track<engineTrackCount&&trackClip[(size_t)track].load();}
    void clearTrackClip(int track){if(track>=0&&track<engineTrackCount)trackClip[(size_t)track].store(false);}
    std::uint64_t noteOnsSent(int track) const {return instruments[(size_t)track]->noteOns;}
    juce::Result setMidiInput(const juce::String& identifier);
    const juce::String& midiInput()const{return midiIdentifier;}
    void setMidiMonitor(int track,bool enabled);
    std::array<bool,128> activeNotes(int track)const;
    void liveMidi(int track,const juce::MidiMessage& message,bool recordable=true){capture.enqueue(track,message,recordable);}
    enum class AudioSource {input,master};
    juce::Result startAudioRecording(const juce::File&,AudioSource);
    AudioTake finishAudioRecording();
    bool audioRecordingFailed()const{return audioRecordFault.load();}
    bool isAudioRecording()const{return recordingAudio.load();}
    double audioRecordingSeconds()const{return recordedAudioSeconds.load();}
    juce::Result startRecording(int track,int countInBars);
    MidiTake finishRecording();
    void drainRecorded(std::vector<CapturedMidi>& events){capture.drain(events);}
    bool isRecording()const{return capture.active.load();}
    double countInRemaining()const{return capture.countIn.load();}
    bool midiInputOverflow()const{return capture.inputOverflow.load();}
    bool recordingOverflow()const{return capture.overflow.load();}
    void setRecordOffset(double ms){capture.timingOffsetMs=std::clamp(ms,-200.,200.);}
    juce::Result loadSample(int,const juce::File&,int root,const SamplerSettings& settings={},std::function<void()> beforeReplace={});
    juce::Result installPreparedSample(int,std::unique_ptr<SampleSynth>&,std::unique_ptr<juce::Synthesiser>& retired,
        std::function<void()> beforeReplace={});
    std::shared_ptr<const SampleAsset> sampleAsset(int)const;
    void loadPlugin(int,const juce::PluginDescription&,std::function<void(juce::Result)>);
    void loadEffect(int,const juce::PluginDescription&,std::function<void(juce::Result)>,int slot=1);
    void clearEffect(int,int slot=0);
    void useInternal(int);
    juce::AudioPluginInstance* plugin(int);
    juce::AudioPluginInstance* effectPlugin(int,int slot=0); // slot 0 returns the first available effect
    void capturePluginStates(Project&);
    // Undo for a mix edit (volume, pan, sends). Copies the last snapshot if one exists and
    // never calls getStateInformation or takes the audio lock: that lock silences playback.
    void reusePluginStates(Project&);
    // Call when a plugin's own state may have changed (load, restore, editor closed):
    // the next capture re-serialises it, otherwise the cached blob is reused.
    void invalidatePluginStates(){++pluginStateGeneration;}
    // Editor/processor callbacks may come from an audio thread: mark only this instance.
    void invalidatePluginState(int track,int slot)noexcept{if(track>=0&&track<engineTrackCount&&slot>=0&&slot<=maxTrackEffects)pluginStateDirty[(size_t)track][(size_t)slot].value.store(true,std::memory_order_release);}
    void restorePluginState(int,const juce::String&);
    void restoreEffectState(int,const juce::String&,int slot=1);
    // Same processing graph for playback and export. Export temporarily owns the engine.
    bool dryRender=false;   // set only while an export owns the engine (AudioExportOptions::dry)
    juce::Result exportAudio(const Project&,const juce::File&,int onlyTrack,bool mp3,std::function<bool()> cancelled,std::function<void(double)> progress,double* rawPeak=nullptr,AudioExportOptions options={});
    // Worker only, exclusive offline ownership as exportAudio. Raw float mix plus
    // context-preserving post-insert/fader track taps; never an export UI mode.
    juce::Result renderAnalysis(const Project&,const juce::File& emptyDirectory,const std::vector<int>& tracks,
        std::function<bool()> cancelled,std::function<void(double)> progress);

    void markMissing(int);
    juce::Optional<PositionInfo> getPosition() const override;
    void audioDeviceAboutToStart(juce::AudioIODevice*) override;
    void audioDeviceStopped() override;
    void audioDeviceIOCallbackWithContext(const float* const*,int,float* const*,int,int,const juce::AudioIODeviceCallbackContext&) override;
private:
    friend struct EngineAuditTests;
    MidiCapture capture;
    std::unique_ptr<AudioTakeRecorder> audioRecorder;
    std::atomic<bool> recordingAudio{false},audioRecordFault{false};std::atomic<unsigned> recordingReaders{0};std::atomic<double> recordedAudioSeconds{0};
    AudioSource audioSource=AudioSource::input;AudioTake lastAudioTake;
    std::optional<juce::AudioDeviceManager::AudioDeviceSetup> audioInputRestore,audioInputActivated;
    juce::AudioBuffer<float> audioInputScratch{2,512};
    void captureAudio(const float* const*,int,int,AudioSource);
    void finalizeOutput(float* const*,int,int);

    juce::String midiIdentifier;bool ownsMidiInput=false;
    MidiTake takeInfo;
    std::array<std::array<unsigned char,16*128>,engineTrackCount> liveHeld{}; // high bit: key released under sustain
    std::array<std::array<bool,16>,engineTrackCount> livePedal{};
    struct PendingLive {LiveMidiEvent event;int sample=0,order=0;};
    std::unique_ptr<std::array<PendingLive,16384>> pendingLive=std::make_unique<std::array<PendingLive,16384>>();
    int pendingLiveCount=0,pendingLiveCursor=0,inputCallbackCount=0,inputSegmentOffset=0;
    double previousInputBlockTime=0;
    void prepareLiveInput(int count);
    double inputBlockTime=0,recordWallStart=0,deviceOutputLatency=0,deviceInputLatency=0;
    int liveTail=0;bool chaseRecord=false;
    void processLive(int count,double beat,bool capturing);
    std::atomic<bool> delayStorageNeeded{false};
    void prepareDelayLines();
    void refreshLatencies();
    void publishActiveNotes(int track);
    std::array<std::array<std::atomic<std::uint64_t>,2>,engineTrackCount> activeKeyMasks{};
    void chaseLiveRecord(double beat);
    MixerBuses busGraph;
    // Only control threads acquire this mutex. The audio callback uses a bounded atomic
    // entry protocol and never waits for it; controls wait for the current callback to end.
    juce::CriticalSection mutex;
    std::atomic<bool> processing{false},maintenance{false};int controlDepth=0;
    struct EngineControlLock {
        AudioEngine& engine;
        explicit EngineControlLock(AudioEngine& e):engine(e){e.mutex.enter();if(++e.controlDepth==1){e.maintenance.store(true);while(e.processing.load())juce::Thread::yield();}}
        ~EngineControlLock(){if(--engine.controlDepth==0)engine.maintenance.store(false);engine.mutex.exit();}
    };
    struct ProcessingScope {std::atomic<bool>& active;~ProcessingScope(){active.store(false);}};
    std::atomic<double> positionRate{44100},positionLoopFrom{0},positionLoopTo{0};
    std::atomic<bool> positionLooping{false},positionLoopSetting{false};std::atomic<unsigned> positionRevision{0};
    std::atomic<int> timeNumerator{4},timeDenominator{4},reportedLatency{0},hostedCount{0};std::atomic<bool> latencyLimited{false};
    std::atomic<double> pluginBeatOffset{0};
    // Parameter changes made on the audio thread are delivered to plugin editors on
    // the message thread. The audio side only stores the value and queues the lane.
    struct ParameterNotify {int track=0,slot=0,index=0;};
    static constexpr int parameterNotifyCapacity=1024;
    std::array<ParameterNotify,parameterNotifyCapacity> parameterNotifyQueue{};
    std::atomic<int> parameterNotifyHead{0},parameterNotifyTail{0};
    std::atomic<bool> rendering{false};
    struct RenderingScope {std::atomic<bool>& active;explicit RenderingScope(std::atomic<bool>& a):active(a){active.store(true);}~RenderingScope(){active.store(false);}};
    void publishTransport(){positionRevision.fetch_add(1);positionRate=sampleRate;const bool clip=clipPlaybackTrack.load()>=0;positionLoopFrom=clip?clipPlaybackFrom.load():loopFrom.load();positionLoopTo=clip?clipPlaybackTo.load():loopTo.load();positionLooping=clip?clipPlaybackLoop.load():(looping.load()&&!loopBypassed.load());positionLoopSetting=clip?clipPlaybackLoop.load():looping.load();positionRevision.fetch_add(1);}

    std::array<std::unique_ptr<Instrument>,engineTrackCount> instruments;
    std::array<std::atomic<float>,engineTrackCount> meters;
    std::atomic<bool> playing{false},exporting{false},masterClip{false},metronome{false};
    std::array<std::atomic<bool>,engineTrackCount> trackClip{};
    int clickLeft=0,clickPos=0;double clickHz=1000;
    std::atomic<float> masterMeter{0},cpuLoadPct{0.f};
    std::array<std::array<std::atomic<float>,2>,engineTrackCount> sideMeters{};
    std::array<std::atomic<float>,2> masterSides{};
    static constexpr int spectrumCapacity=4096;
    // Kept on the heap: AudioEngine instances live on the stack in tests and tools.
    struct SpectrumStorage {
        std::array<std::array<std::atomic<float>,spectrumCapacity>,4> samples{};
        std::atomic<std::uint32_t> write{0};
        SpectrumStorage(){for(auto& channel:samples)for(auto& value:channel)value.store(0,std::memory_order_relaxed);}
    };
    std::unique_ptr<SpectrumStorage> spectrumStorage=std::make_unique<SpectrumStorage>();
    std::atomic<int> spectrumTrack{-1};
    void captureSpectrum(int track,const juce::AudioBuffer<float>& block,int count,bool processed);
    void clearMeters(){for(auto& track:activeKeyMasks)for(auto& word:track)word.store(0,std::memory_order_relaxed);masterMeter=0;for(auto& meter:meters)meter=0;for(auto& side:masterSides)side=0;for(auto& pair:sideMeters)for(auto& side:pair)side=0;}
    std::atomic<double> currentBeat{0},currentSeconds{0},tempo{122};
    std::atomic<int> clipPlaybackTrack{-1};
    std::atomic<bool> clipPlaybackLoop{true};
    std::vector<TimedEvent> selectedNoteEvents;
    int selectedNoteTrack=-1;
    std::atomic<double> clipPlaybackFrom{0},clipPlaybackTo{0};
    Handoff<ScheduleState> schedules;
    juce::CriticalSection publishedLock;ScheduleState published;bool publishedValid=false;
    Handoff<MixState> mixes;
    SamplePitchMonitor pitchMonitor;
    std::unique_ptr<SampleAudition> sampleAudition; // protected by mutex
    std::atomic<bool> auditioning{false},auditionLoop{false};
    std::atomic<int> auditionTrack{-1},auditionNote{-1};
    void mixSampleAudition(float* const*,int channels,int count);
    Handoff<PreviewClip> previews;
    std::atomic<bool> previewing{false};
    std::atomic<std::uint64_t> previewGeneration{0};
    void mixPreview(float* const* output,int channels,int count);
    void swapInstrument(int track,std::unique_ptr<juce::AudioPluginInstance> next,int effectSlot,const juce::PluginDescription&);
    double sampleRate=44100,master=.8;
    std::atomic<double> length{0},loopFrom{0},loopTo{0};
    // Serialised plugin state, reused until something invalidates it.
    std::vector<std::string> cachedInstrumentStates;
    std::vector<std::array<std::string,maxTrackEffects>> cachedEffectStates;
    std::array<std::string,maxTrackEffects> cachedMasterEffectStates;
    struct DirtyPluginState {std::atomic<bool> value{false};};
    std::array<std::array<DirtyPluginState,maxTrackEffects+1>,engineTrackCount> pluginStateDirty;
    std::uint64_t pluginStateGeneration=1,pluginStateCaptured=0;
    const VolumeAutomation* masterAutomation=nullptr; // inside the adopted MixState
    std::atomic<bool> laneTempo{false};
    std::uint64_t latencySignature=0;   // audio thread: the chain and latencies the delay compensation was last computed for   // the master tempo lane set `tempo` in the last block (audio thread)
    std::vector<float> masterGains=std::vector<float>((size_t)Instrument::maxDelay,1.f); // allocated once
    int blockSize=512;
    double deviceRate=44100;
    int deviceBlock=512;
    std::atomic<bool> looping{false},loopBypassed{false},needsReset{true},needsChase{false},needsResync{false},hardReset{true};
    std::array<std::array<std::uint64_t,maxTrackEffects+1>,engineTrackCount> loadRevision{};
    std::shared_ptr<int> lifetime=std::make_shared<int>(0);
    std::array<std::vector<float>,maxTracks> detectorSignals;
    void prepareBuses(double rate,int block);
    void detachSource(int track,int mode,std::unique_ptr<juce::Synthesiser> sampler,std::unique_ptr<juce::AudioPluginInstance>& oldPlugin,std::unique_ptr<juce::Synthesiser>& oldSampler);
    void loadHosted(int track,juce::PluginDescription,int effectSlot,std::function<void(juce::Result)>);
    void restoreHosted(int track,const juce::String& state,int effectSlot);
    void adoptState();
    void adoptWhileStopped();
    void applyMix(const MixState&,bool snap);
    void resetAt(double beat);
    void resyncAt(double beat);
    void flushIdle(int count);
    void click(float* const* output,int channels,int count,double beat,bool force=false);
    struct AnalysisCapture;
    juce::Result renderExport(const Project&,const juce::File&,int,bool,std::function<bool()>,std::function<void(double)>,double*,AudioExportOptions,AnalysisCapture*);
    void render(float* const* output,int channels,int count,double beat,int onlyTrack=-1,bool schedule=true,AnalysisCapture* analysisCapture=nullptr,double until=std::numeric_limits<double>::max());   // until: nothing scheduled from there on is struck
    void applySoundAutomation(Instrument&,double beat);
    void applyParameterAutomation(Instrument&,double beat,int slot);
    void processHosted(Instrument&,juce::AudioPluginInstance&,juce::AudioBuffer<float>&,juce::MidiBuffer&,double beat,int slot);
};
}
