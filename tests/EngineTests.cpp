// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
// Audio engine: edits while playing touch only what changed, loop wraps and stops release
// notes, publishing never waits for the audio thread, MP3 export is gapless.
#include "../Source/AudioEngine.h"
#include "../Source/AudioReference.h"
#include "../Source/ExportSupport.h"
#include "../Source/ArrangementAudit.h"
#include <cmath>
#include "../Source/core/Mp3Encoder.h"
#include <iostream>
#include <stdexcept>
static void check(bool b,const char* m){if(!b)throw std::runtime_error(m);}
#include "SpectrumChecks.h"
void runDynamicsTests();
void runMixAnalysisTests();
void runMasteringTests();
void runAssistantProjectTests();
void runSidechainTests();
void runOfflineExportTests();
void runImprovementEngineTests();
void runStudioEngineTests();
void runVocalChopsTests();
void runSampleImportTests();
void runAudioAnalysisTests();
void runEngineAuditTests();
void runDeepAuditEngineTests();
void runRecordedRegionTests();
int main(int argc,char** argv){
    std::cout<<std::unitbuf;   // a crash still shows the last check that passed (ctest --output-on-failure)
    juce::SystemStats::setApplicationCrashHandler([](void*){std::cerr<<"CRASH\n"<<juce::SystemStats::getStackBacktrace()<<std::flush;});
    juce::ScopedJuceInitialiser_GUI gui;
    try{
        if(argc==2&&juce::String(argv[1])=="--sample-import-test"){runSampleImportTests();return 0;}
        if(argc==2&&juce::String(argv[1])=="--audio-analysis-test"){runAudioAnalysisTests();return 0;}
        if(argc==2&&juce::String(argv[1])=="--vocal-chops-test"){runVocalChopsTests();return 0;}
        if(argc==2&&juce::String(argv[1])=="--eq-spectrum"){runSpectrumChecks();return 0;}
        if(argc==2&&juce::String(argv[1])=="--sidechain"){runSidechainTests();return 0;}
        if(argc>=2&&juce::String(argv[1])=="--render-benchmark"){   // CPU of a full song render, for profiling (not a ctest)
            fga::AudioEngine engine(fga::AudioEngine::Offline{});auto p=fga::newProject(argc>2?juce::String(argv[2]).getIntValue():0);p.settings.randomAutomation=false;fga::generate(p,fga::Scope::song,0,0,4242);
            if(argc>3){const int bars=juce::String(argv[3]).getIntValue();p.sections={{fga::Section::main,bars,"Bench"}};p.normalise();fga::generate(p,fga::Scope::song,0,0,4242);}
            const auto file=juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("fga-bench",".wav",false);
            const auto t0=juce::Time::getMillisecondCounterHiRes();const auto r=engine.exportAudio(p,file,-1,false,[]{return false;},[](double){});const double ms=juce::Time::getMillisecondCounterHiRes()-t0;
            const double seconds=p.length()*60/p.settings.bpm;file.deleteFile();std::cout<<(r.wasOk()?"OK ":"FAIL ")<<seconds<<" s of audio rendered in "<<ms/1000<<" s ("<<seconds*1000/ms<<"x real time)"<<std::endl;return r.wasOk()?0:1;}
        if(argc==2&&juce::String(argv[1])=="--form-dump"){   // section forms per genre over 20 new songs (not a ctest)
            const char* names="MIBUDO";
            for(int genre=0;genre<fga::numGenres;++genre){int breakAfterIntro=0,dropNoBuild=0,drops=0;std::string first;
                for(std::uint32_t seed=1;seed<=20;++seed){auto p=fga::newProject(genre);p.settings.randomAutomation=false;fga::generate(p,fga::Scope::song,0,0,seed*7919u);
                    std::string f;for(const auto& s:p.sections)f+=names[(int)s.type];if(seed<=3)first+=f+" ";
                    if(f.size()>1&&f[0]=='I'&&f[1]=='B')++breakAfterIntro;
                    for(size_t i=0;i<f.size();++i)if(f[i]=='D'){++drops;if(i==0||f[i-1]!='U')++dropNoBuild;}}
                std::cout<<"FORM genre="<<genre<<" distinct="<<[&]{std::set<std::string> u;for(std::uint32_t seed=1;seed<=20;++seed){auto q=fga::newProject(genre);q.settings.randomAutomation=false;fga::generate(q,fga::Scope::song,0,0,seed*7919u);std::string f;for(const auto& s:q.sections)f+=names[(int)s.type];u.insert(f);}return u.size();}()<<" breakAfterIntro="<<breakAfterIntro<<"/20 dropWithoutBuild="<<dropNoBuild<<"/"<<drops<<" e.g. "<<first<<"\n";}
            return 0;}
        if(argc==3&&juce::String(argv[1])=="--music-dump"){   // notes, sections and chords of each genre's song, for a musical review (not a ctest)
            const juce::File folder(argv[2]);folder.createDirectory();
            for(int genre=0;genre<fga::numGenres;++genre)for(std::uint32_t seed:{4242u,777u}){auto p=fga::newProject(genre);p.settings.randomAutomation=false;fga::generate(p,fga::Scope::song,0,0,seed);
                juce::String out;out<<"{\"genre\":"<<genre<<",\"bpm\":"<<p.settings.bpm<<",\"key\":"<<p.settings.key<<",\"scale\":"<<p.settings.scale<<",\"sections\":[";
                for(size_t si=0;si<p.sections.size();++si)out<<(si?",":"")<<"["<<(int)p.sections[si].type<<","<<p.sections[si].bars<<","<<p.sectionStart((int)si)<<"]";
                out<<"],\"chords\":[";for(int b=0;b*4<p.length();++b)out<<(b?",":"")<<"\""<<fga::chordNameAt(p,b*4.+.01)<<"\"";
                out<<"],\"tracks\":[";bool first=true;
                for(int ti=0;ti<(int)p.tracks.size();++ti){const auto& t=p.tracks[(size_t)ti];out<<(first?"":",")<<"{\"i\":"<<ti<<",\"name\":\""<<juce::String(t.name).replace("\"","")<<"\",\"notes\":[";first=false;bool n0=true;
                    for(int ci=0;ci<(int)t.clips.size();++ci){const double at=p.clipStart(ti,ci);for(const auto& n:t.clips[(size_t)ci].notes){out<<(n0?"":",")<<"["<<juce::String(at+n.start,4)<<","<<juce::String(n.length,4)<<","<<n.pitch<<","<<n.velocity<<"]";n0=false;}}
                    out<<"]}";}
                out<<"]}";folder.getChildFile("g"+juce::String(genre)+"-"+juce::String(seed)+".json").replaceWithText(out);}
            return 0;}
        if(argc==2&&juce::String(argv[1])=="--assistant-project"){runAssistantProjectTests();return 0;}
        if(argc==2&&juce::String(argv[1])=="--mastering-assistant"){runMasteringTests();return 0;}
        if(argc==2&&juce::String(argv[1])=="--mix-assistant"){runMixAnalysisTests();return 0;}
        if(argc==2&&juce::String(argv[1])=="--dynamics"){runDynamicsTests();return 0;}
        if(argc==2&&juce::String(argv[1])=="--offline-export"){runOfflineExportTests();return 0;}
        if(argc==2&&juce::String(argv[1])=="--improvements"){runImprovementEngineTests();return 0;}
        if(argc==2&&juce::String(argv[1])=="--deep-audit"){runDeepAuditEngineTests();runRecordedRegionTests();return 0;}
        if(argc==3&&juce::String(argv[1])=="--harmony-recheck-audio")return fga::writeHarmonyRecheckAudio(juce::File(argv[2]))?0:1;
        if(argc==3&&juce::String(argv[1])=="--arrangement-audit")return fga::writeArrangementAudit(juce::File(argv[2]))?0:1;
        if(argc==3&&juce::String(argv[1])=="--development-audit")return fga::writeDevelopmentAudit(juce::File(argv[2]))?0:1;
        if(argc==3&&juce::String(argv[1])=="--lift-audit")return fga::writeLiftAudit(juce::File(argv[2]))?0:1;
        if(argc==3&&juce::String(argv[1])=="--club-audit")return fga::writeClubAudioAudit(juce::File(argv[2]))?0:1;
        if(argc==3&&juce::String(argv[1])=="--electronic-audit"){
            const juce::File folder(argv[2]);check(folder.createDirectory().wasOk(),"electronic audit folder");
            fga::AudioEngine engine(fga::AudioEngine::Offline{});
            for(int genre:{fga::technoGenre,fga::electroHouseGenre}){
                auto project=fga::newProject(genre);project.sections={{fga::Section::drop,8,"Drop"}};
                for(auto& track:project.tracks){track.freeTimeline=false;track.clips.assign(1,{});track.parameters.clear();}
                project.normalise();fga::generate(project);double peak=0;const auto file=folder.getChildFile(juce::String(genre)+".wav");
                check(engine.exportAudio(project,file,-1,false,[]{return false;},[](double){},&peak).wasOk(),"electronic guide export");
                check(std::isfinite(peak)&&peak>.01&&peak<.9985,"electronic guide mix remains audible and below clipping");
                std::cout<<"PASS electronic guide genre="<<genre<<" peak="<<peak<<"\n";
            }return 0;
        }
        if(argc==2&&juce::String(argv[1])=="--engine-audit"){runEngineAuditTests();return 0;}
        runSpectrumChecks();runImprovementEngineTests();runStudioEngineTests();runEngineAuditTests();
        {   // the newer project fields survive save and load: tempo lane, vocal phrase and bars, automatic section chords
            auto p=fga::newProject(0);p.settings.randomAutomation=false;fga::generate(p,fga::Scope::song,0,0,4242);
            p.tempoAutomation.enabled=true;p.tempoAutomation.points={{0,fga::automationFromBpm(120),0},{16,fga::automationFromBpm(110),.3}};
            p.settings.vocalsPresent=true;p.settings.vocalPhrase=4;{fga::Project varied;check(fga::projectFromJson(fga::projectJson(p),varied).wasOk()&&varied.settings.vocalPhrase==4,"phrases of varied length stay with the project");}
            {auto sung=p;sung.unsungLead={{1,8,{{0.,.5,72,90,0},{1.25,.25,74,88,0}}},{2,16,{{.5,1.,76,91,0}}}};fga::Project back;const bool read=fga::projectFromJson(fga::projectJson(sung),back).wasOk();
             check(read&&back.unsungLead.size()==2&&back.unsungLead[0].section==1&&back.unsungLead[1].bars==16&&back.unsungLead[0].notes==sung.unsungLead[0].notes&&back.unsungLead[1].notes==sung.unsungLead[1].notes,"the melody the bass and the drums answer under a singer stays with the project");}
            p.settings.vocalPhrase=3;p.settings.vocalBars={1,0,1,1,0};p.normalise();
            bool anyAutomatic=false;for(const auto& sec:p.sections)anyAutomatic=anyAutomatic||sec.harmony.automatic;
            fga::Project q;check(fga::projectFromJson(fga::projectJson(p),q).wasOk(),"project with the newer fields reloads");
            bool same=q.tempoAutomation==p.tempoAutomation&&q.settings.vocalPhrase==3&&q.settings.vocalBars==p.settings.vocalBars&&q.sections.size()==p.sections.size();
            for(size_t i=0;same&&i<p.sections.size();++i)same=q.sections[i].harmony.automatic==p.sections[i].harmony.automatic&&q.sections[i].harmony.enabled==p.sections[i].harmony.enabled;
            check(anyAutomatic&&same,"tempo lane, vocal phrase/bars and automatic section chords round-trip through the project file");
            for(size_t t=0;t<p.tracks.size()&&same;++t)same=q.tracks[t].clips==p.tracks[t].clips;check(same,"the generated MIDI round-trips exactly");
            std::cout<<"PASS project file round trip of the 0.57.2x fields\n";
        }
        {   // CHORDS / GROOVE / FORM FROM AUDIO on synthetic audio at 120 BPM (2 beats a second)
            constexpr double rate=22050;const double bps=2;auto tone=[&](std::vector<float>& x,double from,double to,std::initializer_list<int> notes,float level){
                for(int n:notes){const double f=440*std::pow(2.,(n-69)/12.);for(int s=(int)(from*rate);s<(int)(to*rate)&&s<(int)x.size();++s)for(int h=1;h<=3;++h)x[(size_t)s]+=level/h*(float)std::sin(juce::MathConstants<double>::twoPi*f*h*s/rate);}};
            std::vector<float> loop((size_t)(rate*32),0.f);const std::vector<std::vector<int>> chords{{48,60,64,67},{53,60,65,69},{55,62,67,71},{57,60,64,69}};
            for(int bar=0;bar<16;++bar)tone(loop,bar*2.,bar*2.+1.95,{chords[(size_t)(bar%4)][0],chords[(size_t)(bar%4)][1],chords[(size_t)(bar%4)][2],chords[(size_t)(bar%4)][3]},.05f);
            const auto a=fga::audioref::analyse(loop,rate,0,bps,16);check(a.key==0&&a.scale==0,"C - F - G - Am audio is in C major");
            auto p=fga::newProject(0);p.sections={{fga::Section::main,8,"A"},{fga::Section::main,8,"B"}};p.normalise();
            check(fga::audioref::fitChords(p,a)==2&&p.sections[0].harmony.degrees[0]==0&&p.sections[0].harmony.degrees[1]==3&&p.sections[0].harmony.degrees[2]==4&&p.sections[0].harmony.degrees[3]==5,"chords from audio: I - IV - V - vi");
            std::vector<float> clicks((size_t)(rate*16),0.f);   // 16ths, the off-16ths a fifth of a 16th late, the beats loud
            for(int k=0;k<128;++k){const double beat=k*.25+(k%2?.05:0);const int at=(int)(beat/bps*rate);for(int s=0;s<200&&at+s<(int)clicks.size();++s)clicks[(size_t)(at+s)]=(k%4==0?.9f:.35f)*(float)std::exp(-s/40.)*(float)std::sin(s*.9);}
            std::array<double,16> offsets{},accents{};const auto g=fga::audioref::analyse(clicks,rate,0,bps,8);check(fga::audioref::grooveFrom(g,offsets,accents),"groove from audio finds the attacks");
            check(offsets[1]>.03&&offsets[1]<.07&&std::abs(offsets[0])<.02&&accents[0]>accents[1],"groove from audio: late off-16ths, loud beats");
            std::vector<float> song((size_t)(rate*2*64),0.f);const float levels[]{.02f,.08f,.08f,.02f,.06f,.2f,.2f,.02f};
            for(int block=0;block<8;++block)for(int bar=0;bar<8;++bar)tone(song,(block*8+bar)*2.,(block*8+bar)*2.+1.9,{57,64},levels[block]);
            const auto form=fga::audioref::formFrom(fga::audioref::analyse(song,rate,0,bps,64));
            bool shape=form.size()>=4&&form.front().type==fga::Section::intro&&form.back().type==fga::Section::outro&&std::any_of(form.begin(),form.end(),[](const fga::SongSection& s){return s.type==fga::Section::drop&&s.bars==16;});
            check(shape,"song form from a reference: intro, ..., a 16-bar drop, outro");
            std::cout<<"PASS audio reference: chords I-IV-V-vi, groove offset "<<offsets[1]<<", form of "<<form.size()<<" sections\n";
        }
        {   // MASTER TEMPO lane: a lane held at 60 BPM doubles a 120 BPM song's exported length
            fga::AudioEngine tempoEngine(fga::AudioEngine::Offline{});auto song=fga::newProject(0);song.sections={{fga::Section::main,2,"Tempo"}};song.normalise();fga::generate(song,fga::Scope::song,0,0,4242);song.settings.bpm=120;song.normalise();
            auto seconds=[&](const fga::Project& p){const auto file=juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("fga-tempo",".wav",false);
                check(tempoEngine.exportAudio(p,file,-1,false,[]{return false;},[](double){},nullptr,{44100,24,fga::AudioExportMode::legacy}).wasOk(),"tempo lane export");
                juce::WavAudioFormat wav;std::unique_ptr<juce::AudioFormatReader> r(wav.createReaderFor(file.createInputStream().release(),true));const double s=r?r->lengthInSamples/r->sampleRate:0;r.reset();file.deleteFile();return s;};
            const double constant=seconds(song);auto slow=song;slow.tempoAutomation.enabled=true;slow.tempoAutomation.points={{0,fga::automationFromBpm(60),0}};slow.normalise();const double halved=seconds(slow);
            const double music=song.secondsAt(song.length());check(std::abs((halved-constant)-music)<.1,"a tempo lane at half the BPM adds the song's length once (every beat twice as long)");
            std::cout<<"PASS master tempo lane export: "<<constant<<" s at 120 BPM, "<<halved<<" s with the lane at 60 BPM\n";
        }
        {
            fga::AudioEngine live(fga::AudioEngine::Offline{});fga::Project song;song.normalise();fga::applyGenre(song,0);song.settings.bpm=120;song.sections={{fga::Section::main,4,"Live feel"}};
            for(auto& t:song.tracks){t.clips.assign(1,{});t.gain=0;t.engine.reverb=t.engine.chorus=0;}song.tracks[0].gain=.5;song.normalise();fga::generate(song);
            juce::AudioBuffer<float> block(2,512);juce::AudioIODeviceCallbackContext context;auto tick=[&]{live.audioDeviceIOCallbackWithContext(nullptr,0,block.getArrayOfWritePointers(),2,512,context);};
            auto strikes=[&](double density){song.settings.density=density;fga::applyGlobalFeel(song,fga::densityFeel);live.publish(song);const auto before=live.noteOnsSent(0);live.play(true);while(live.position()<3)tick();const auto n=live.noteOnsSent(0)-before;live.stop();tick();return n;};
            const auto sparse=strikes(.05),busy=strikes(.95);check(busy>sparse,"global Density changes actual audio-thread MIDI note-on activity");
            live.publish(song);live.play(true);tick();const double before=live.position();song.settings.swing=.8;fga::applyGlobalFeel(song,fga::swingFeel);live.publish(song);tick();
            check(live.isPlaying()&&live.position()>before,"applying global feel replaces MIDI while playback continues");live.stop();tick();
        }

        fga::AudioEngine engine;engine.devices.closeAudioDevice(); // drive the callback by hand
        {
            auto manual=fga::newProject(1);manual.sections={{fga::Section::main,4,"Main"}};manual.normalise();
            for(auto& t:manual.tracks)for(auto& c:t.clips)c.notes.clear();int ti=manual.addMidiTrack();manual.tracks[(size_t)ti].clips[0].notes={{0,1,72,110,0}};
            engine.publish(manual);engine.play(true);juce::AudioBuffer<float> buffer(2,512);juce::AudioIODeviceCallbackContext context;float peak=0;
            for(int block=0;block<48;++block){engine.audioDeviceIOCallbackWithContext(nullptr,0,buffer.getArrayOfWritePointers(),2,512,context);peak=std::max(peak,buffer.getMagnitude(0,512));}
            check(peak>.001f&&engine.noteOnsSent(ti)>0,"handwritten MIDI track produces guide audio");engine.stop();
        }
        {
            auto dir=juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("fga-crash-tail","",false);dir.createDirectory();const auto sample=dir.getChildFile("Crash.wav"),exported=dir.getChildFile("Crash-export.wav");
            juce::WavAudioFormat wav;{std::unique_ptr<juce::AudioFormatWriter> writer(wav.createWriterFor(sample.createOutputStream().release(),44100,2,16,{},0));check(writer!=nullptr,"create crash sample");juce::AudioBuffer<float> source(2,52920);for(int ch=0;ch<2;++ch)for(int n=0;n<source.getNumSamples();++n)source.setSample(ch,n,.4f*std::sin(n*.071f)*(1.f-n/52920.f));writer->writeFromAudioSampleBuffer(source,0,source.getNumSamples());}
            auto crash=fga::newProject(1);crash.sections={{fga::Section::main,4,"Main"}};crash.normalise();crash.masterAutomation.enabled=false;for(auto& t:crash.tracks){t.volume.enabled=false;for(auto& c:t.clips)c.notes.clear();}
            crash.tracks[16].clips[0].notes={{0,.25,49,110,12}};crash.tracks[16].instrument="sample";crash.tracks[16].instrumentPath=sample.getFullPathName().toStdString();crash.tracks[16].sampleRoot=49;
            check(engine.loadSample(16,sample,49).wasOk(),"load real Crash sample");engine.publish(crash);engine.play(true);juce::AudioBuffer<float> block(2,512);juce::AudioIODeviceCallbackContext context;float tail=0;
            for(int n=0;n<80;++n){engine.audioDeviceIOCallbackWithContext(nullptr,0,block.getArrayOfWritePointers(),2,512,context);if(n>=40)tail=std::max(tail,block.getMagnitude(0,512));}
            check(tail>.001f,"short handwritten drum notes preserve the sample's natural tail");engine.stop();engine.audioDeviceIOCallbackWithContext(nullptr,0,block.getArrayOfWritePointers(),2,512,context);check(block.getMagnitude(0,512)==0,"forced stop silences the ringing Crash sample");
            auto copy=engine.offlineCopy();check(copy!=nullptr,"copy drum sampler");check(copy->exportAudio(crash,exported,16,false,[]{return false;},[](double){}).wasOk(),"export Crash sample tail");
            juce::AudioFormatManager formats;formats.registerBasicFormats();{std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(exported));check(reader!=nullptr,"read exported crash");juce::AudioBuffer<float> audio(2,4096);reader->read(&audio,0,4096,26460,true,true);check(audio.getMagnitude(0,4096)>.001f,"private-copy export retains the complete Crash tail after note-off");}
            engine.useInternal(16);copy.reset();dir.deleteRecursively();
        }
        auto p=fga::newProject(1);p.sections={{fga::Section::main,4,"Main"}};p.normalise();
        for(auto& t:p.tracks)for(auto& c:t.clips)c.notes.clear();
        p.tracks[0].clips[0].notes={{0,12,60,100,0}};p.tracks[4].clips[0].notes={{0,.25,36,100,0}};
        engine.publish(p);engine.play(true);
        juce::AudioBuffer<float> out(2,512);juce::AudioIODeviceCallbackContext context;
        auto run=[&](int blocks){for(int b=0;b<blocks;++b)engine.audioDeviceIOCallbackWithContext(nullptr,0,out.getArrayOfWritePointers(),2,512,context);};
        while(engine.position()<2)run(1);
        check(engine.noteOnsSent(0)==1,"held piano note struck once");
        const auto kick=engine.noteOnsSent(4);
        p.tracks[5].clips[0].notes={{8,.25,38,100,0}};engine.publish(p);run(1);
        check(engine.noteOnsSent(0)==1&&engine.noteOnsSent(4)==kick,"editing another track does not retrigger held notes");
        p.tracks[0].clips[0].notes.push_back({.5,8,64,90,0});engine.publish(p);run(1);
        check(engine.noteOnsSent(0)==2,"only the added held note is struck");
        p.tracks[0].clips[0].notes={{0,12,60,70,0},{.5,8,64,90,0}};engine.publish(p);run(1);
        check(engine.noteOnsSent(0)==3,"a changed held note is restruck, the unchanged one keeps ringing");
        // Mix changes (fader, pan, mute) never restrike notes.
        p.tracks[0].gain=.3;p.tracks[0].pan=.5;engine.updateMix(p);run(2);
        check(engine.noteOnsSent(0)==3,"a fader move does not retrigger");
        // Several publishes before the audio thread runs: the newest wins, nothing leaks.
        for(int k=0;k<20;++k){p.tracks[6].clips[0].notes={{(double)k*.25,.25,39,100,0}};engine.publish(p);engine.collectGarbage();}
        run(1);check(engine.noteOnsSent(0)==3&&engine.isPlaying(),"burst of edits while playing");
        // The audio still sounds while edits stream in (no silent blocks from a busy lock).
        p.tracks[0].clips[0].notes={{0,16,60,100,0}};engine.publish(p);run(1);
        float level=0;for(int b=0;b<8;++b){p.tracks[0].gain=.5+.01*b;engine.updateMix(p);run(1);level=std::max(level,out.getMagnitude(0,512));}
        check(level>1e-4,"playback is audible while the mix is being edited");
        engine.stop();run(1);check(out.getMagnitude(0,512)==0,"stop is silent");
        // Loop: wrapping keeps playing and strikes the loop's notes again.
        p.tracks[0].clips[0].notes={{0,.5,60,100,0}};p.loop=true;p.loopStart=0;p.loopEnd=2;engine.publish(p);engine.setLoop(true,0,2);
        const auto beforeLoop=engine.noteOnsSent(0);engine.play(true);
        for(int b=0;b<200&&engine.noteOnsSent(0)<beforeLoop+3;++b)run(1);
        check(engine.isPlaying()&&engine.position()<2&&engine.noteOnsSent(0)>=beforeLoop+3,"loop wraps and replays its notes");
        engine.stop();run(1);
        // Gapless MP3: decoders that read the Info/LAME frame return exactly the WAV length.
        p.loop=false;
        auto dir=juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("arranger-engine-tests","",false);dir.createDirectory();
        auto mp3=dir.getChildFile("song.mp3");auto r=engine.exportAudio(p,mp3,-1,true,[]{return false;},[](double){});check(r.wasOk(),"MP3 export");
        juce::MemoryBlock data;mp3.loadFileAsData(data);const auto* b=(const std::uint8_t*)data.getData();
        check(data.getSize()>2000&&juce::String((const char*)b+36,4)=="Info"&&juce::String((const char*)b+156,4)=="LAME","MP3 starts with the gapless Info/LAME frame");
        check(((b[177]<<4)|(b[178]>>4))==fga::Mp3Encoder::encoderDelay,"encoder delay recorded");
        const juce::int64 expected=(juce::int64)std::ceil((p.length()*60./p.settings.bpm+3.)*44100);
        if(juce::File("/usr/bin/ffmpeg").existsAsFile()){
            auto raw=dir.getChildFile("decoded.raw");juce::ChildProcess ffmpeg;
            check(ffmpeg.start(juce::StringArray{"/usr/bin/ffmpeg","-loglevel","error","-y","-i",mp3.getFullPathName(),"-f","s16le","-ac","2",raw.getFullPathName()}),"ffmpeg start");
            ffmpeg.waitForProcessToFinish(60000);check(raw.getSize()==expected*4,"decoded MP3 length equals the song exactly (no encoder delay/padding)");
        }
        // Export encoding, tempo metadata and filename/arrangement interchange contract.
        {auto named=p;named.settings.bpm=128.5;named.settings.freeTempo=true;named.settings.key=1;named.settings.scale=0;named.sections={{fga::Section::intro,16,"Intro"},{fga::Section::main,32,"Jackin groove"}};named.normalise();
            check(fga::exportSuffix(named)=="_128.5bpm_Db","filename preserves decimal BPM and flat key spelling");
            check(fga::exportNamedFile(dir.getChildFile("Piano.mid"),named,"mid").getFileName().startsWith("Piano_128.5bpm_Db_"),"MIDI includes tempo and key");
            check(fga::exportNamedFile(dir.getChildFile("Piano_128.5bpm_Db_2026-12-23_18-05-42.mid"),named,"mid").getFileName()=="Piano_128.5bpm_Db_2026-12-23_18-05-42.mid","filename suffix and date are not duplicated");
            check(fga::exportNamedFile(dir.getChildFile("Piano_2026-12-23_18-05-42.mid"),named,"mid").getFileName()=="Piano_128.5bpm_Db_2026-12-23_18-05-42.mid","tempo and key come before the date");
            const juce::Time when(2026,11,23,18,5,42);check(fga::fileStamp(when)=="2026-12-23_18-05-42","date and time read year, month, day, hour, minute, second");
            check(fga::fileStampIn(fga::exportNamedFile(dir.getChildFile("Piano.mid"),named,"mid").getFileName()).length()==fga::fileStampLength&&fga::fileStampIn(fga::stampedFile(dir.getChildFile("My preset.fgs")).getFileName()).length()==fga::fileStampLength&&fga::stampedFile(dir.getChildFile("My preset.fgs")).hasFileExtension("fgs"),"exports and saved files carry date and time");
            check(fga::withoutFileStamp("Song_2026-12-23_18-05-42")=="Song"&&fga::withoutFileStamp("Song 2026")=="Song 2026"&&fga::fileStampAt("2026-12-23")<0,"the song's own name is the name without the date");
            check(fga::exportStemFile(dir.getChildFile("Song_128.5bpm_Db-stems-2026-12-23_18-05-42"),named,0,"wav").getFileNameWithoutExtension().endsWith("_128.5bpm_Db_2026-12-23_18-05-42"),"stems carry the date of their folder");
            check(fga::exportTime(90.1234)=="01:30.123"&&fga::exportTime(3601.001)=="01:00:01.001","arrangement timestamps retain milliseconds and hours");
            const auto text=fga::exportArrangementText(named);check(text.contains("00:00.000 - "+fga::exportTime(64*60./128.5)+"  Intro")&&text.contains(fga::exportTime(64*60./128.5)+" - "+fga::exportTime(192*60./128.5)+"  Jackin groove"),"section ranges derive from beats at the actual tempo");
            for(double rate:{44100.,48000.,96000.})for(int bits:{16,24}){const fga::AudioExportOptions settings{rate,bits};auto file=dir.getChildFile("encoding-"+juce::String(settings.sampleRate,0)+"-"+juce::String(bits)+".wav");check(engine.exportAudio(p,file,0,false,[]{return false;},[](double){},nullptr,settings).wasOk(),"export requested WAV encoding");juce::WavAudioFormat format;std::unique_ptr<juce::AudioFormatReader> reader(format.createReaderFor(file.createInputStream().release(),true));check(reader&&reader->sampleRate==settings.sampleRate&&reader->bitsPerSample==(unsigned)settings.bitDepth,"WAV header records selected sample rate and depth");check(std::abs(reader->metadataValues.getValue(juce::WavAudioFormat::acidTempo,"").getDoubleValue()-p.settings.bpm)<.001&&reader->metadataValues.getValue(juce::WavAudioFormat::acidOneShot,"")=="1","tempo metadata preserves full-song tails without declaring an incorrect loop");juce::AudioBuffer<float> samples(2,8192);reader->read(&samples,0,8192,4096,true,true);check(samples.getMagnitude(0,8192)>1e-4,"encoded WAV contains audible music");}
            for(bool guarded:{false,true})for(bool mp3:{false,true}){
                const auto target=dir.getChildFile(mp3?"cancel-at-publish.mp3":"cancel-at-publish.wav");
                check(target.replaceWithText("previous export"),"late cancellation fixture");bool cancel=false;
                const auto result=engine.exportAudio(p,target,0,mp3,[&]{return cancel;},[&](double progress){if(progress>=1)cancel=true;},nullptr,{48000,24,guarded});
                std::cout<<"Cancel at publication "<<(mp3?"MP3":"WAV")<<" guarded="<<guarded<<": result="<<result.getErrorMessage()<<", previous_file="<<(target.loadFileAsString()=="previous export")<<"\n";
                check(cancel&&result.failed()&&target.loadFileAsString()=="previous export"&&!engine.isExporting(),"cancellation at final progress must preserve the previous export and release the engine");
            }
            auto cancelled=dir.getChildFile("cancelled.wav");check(engine.exportAudio(p,cancelled,0,false,[]{return true;},[](double){},nullptr,{48000,16}).failed()&&!cancelled.existsAsFile()&&!engine.isExporting(),"cancelled export restores the engine and leaves no partial WAV");
            check(engine.exportAudio(p,dir.getChildFile("invalid.wav"),0,false,[]{return false;},[](double){},nullptr,{48000,12}).failed()&&!engine.isExporting(),"invalid encoding leaves engine available");
        }
        dir.deleteRecursively();
        // After an export the engine plays again.
        engine.publish(p);engine.play(true);run(4);check(engine.isPlaying()&&engine.position()>0,"playback after export");
        // Export on a private copy: the live engine keeps playing, untouched, and the copy's
        // sampler (shared sample data) renders the same audio as the live one.
        {
            auto sampleDir=juce::File::createTempFile("fga-sample");sampleDir.createDirectory();auto wav=sampleDir.getChildFile("hit.wav");
            {juce::WavAudioFormat wf;std::unique_ptr<juce::AudioFormatWriter> w(wf.createWriterFor(wav.createOutputStream().release(),44100,1,16,{},0));juce::AudioBuffer<float> hit(1,4410);for(int s=0;s<4410;++s)hit.setSample(0,s,(float)std::sin(s*.07)*(1.f-s/4410.f));w->writeFromAudioSampleBuffer(hit,0,4410);}
            check(engine.loadSample(4,wav,36).wasOk(),"sample loads off the audio thread");
            engine.publish(p);engine.play(true);run(2);const double before=engine.position();
            auto copy=engine.offlineCopy();check(copy!=nullptr,"offline copy of built-in and sampler tracks");
            auto a=sampleDir.getChildFile("live.wav"),b=sampleDir.getChildFile("copy.wav");
            bool playbackDuringExport=false;
            check(copy->exportAudio(p,b,4,false,[]{return false;},[&](double){if(!playbackDuringExport){run(1);playbackDuringExport=engine.position()>before;}}).wasOk(),"export on the private copy");
            check(playbackDuringExport&&engine.isPlaying()&&engine.position()>before,"the live callback advances while a private export is in progress");
            const double afterExport=engine.position();
            run(1);check(engine.position()>afterExport,"and still advances");
            check(engine.exportAudio(p,a,4,false,[]{return false;},[](double){}).wasOk(),"reference export");
            juce::AudioFormatManager fm;fm.registerBasicFormats();std::unique_ptr<juce::AudioFormatReader> ra(fm.createReaderFor(a)),rb(fm.createReaderFor(b));
            check(ra&&rb&&ra->lengthInSamples==rb->lengthInSamples,"same export length");
            juce::AudioBuffer<float> ba(2,(int)ra->lengthInSamples),bb(2,(int)rb->lengthInSamples);ra->read(&ba,0,ba.getNumSamples(),0,true,true);rb->read(&bb,0,bb.getNumSamples(),0,true,true);
            float diff=0;for(int ch=0;ch<2;++ch)for(int s=0;s<ba.getNumSamples();++s)diff=std::max(diff,std::abs(ba.getSample(ch,s)-bb.getSample(ch,s)));
            check(diff<1e-6f&&ba.getMagnitude(0,0,ba.getNumSamples())>1e-3f,"the private export equals the live engine's export");
            ra.reset();rb.reset();sampleDir.deleteRecursively();engine.useInternal(4);
        }
        // Sample browser audition: plays with the transport stopped, stops at once.
        {
            engine.stop();run(1);juce::AudioBuffer<float> tone(1,44100);for(int s=0;s<44100;++s)tone.setSample(0,s,.5f*(float)std::sin(s*.05));
            engine.startPreview(std::move(tone),44100);run(1);check(engine.isPreviewing()&&out.getMagnitude(0,512)>.1f&&out.getMagnitude(1,512)>.1f,"preview sounds on both sides while stopped");
            engine.stopPreview();run(1);check(!engine.isPreviewing()&&out.getMagnitude(0,512)==0,"preview stops at once");
            juce::AudioBuffer<float> blip(2,64);blip.clear();blip.setSample(0,0,1);engine.startPreview(std::move(blip),44100);run(2);check(!engine.isPreviewing(),"a finished preview reports it");
        }
        // Delay compensation line: a track is delayed by exactly the difference in latency.
        {
            fga::Instrument track(4);check(track.delayLine.getNumSamples()==0,"idle instruments do not reserve delay storage");track.delay=100;juce::AudioBuffer<float> unprepared(2,16);unprepared.clear();unprepared.setSample(0,3,.5f);unprepared.setSample(1,3,-.5f);track.applyDelay(unprepared,16);check(unprepared.getSample(0,3)==0.f&&unprepared.getSample(1,3)==0.f&&track.delayLine.getNumSamples()==0&&!track.delayUsed,"unprepared delay storage stays silent without allocating");unprepared.setSample(0,3,.5f);unprepared.setSample(1,3,-.5f);track.delayLine.setSize(1,fga::Instrument::maxDelay);track.applyDelay(unprepared,16);check(unprepared.getSample(0,3)==0.f&&unprepared.getSample(1,3)==0.f&&track.delayLine.getNumChannels()==1&&!track.delayUsed,"mono delay storage is silenced safely");unprepared.setSample(0,3,.5f);unprepared.setSample(1,3,-.5f);track.delayLine.setSize(2,16);track.applyDelay(unprepared,16);check(unprepared.getSample(0,3)==0.f&&unprepared.getSample(1,3)==0.f&&track.delayLine.getNumSamples()==16&&!track.delayUsed,"undersized delay storage is silenced safely");track.delayLine.setSize(2,fga::Instrument::maxDelay);track.delay=100;juce::AudioBuffer<float> block(2,256);block.clear();block.setSample(0,3,1);block.setSample(1,3,-1);
            track.applyDelay(block,256);check(block.getSample(0,103)==1&&block.getSample(1,103)==-1&&block.getMagnitude(0,0,103)==0,"delay line shifts by the latency difference");
            block.clear();track.applyDelay(block,256);check(block.getMagnitude(0,256)==0,"nothing left behind");
            track.reset();check(!track.delayUsed,"reset clears the line");
            const int base=fga::PublishedAudio::live.load();
            fga::DelayPublication pub;pub.setSize(2,128);check(fga::PublishedAudio::live.load()==base+1,"published delay storage is one allocation");
            auto* held=pub.load();pub.setSize(2,256);check(fga::PublishedAudio::live.load()==base+2&&held->frames==128,"a replacement stays alive while the callback still observes the old buffer");
            pub.collect();check(fga::PublishedAudio::live.load()==base+2&&held->frames==128,"collect waits until the callback observes the replacement");
            check(pub.load()->frames==256,"the callback reads the published buffer");pub.collect();check(fga::PublishedAudio::live.load()==base+1,"the retired buffer is freed only after the callback has moved on");
        }
        std::cout<<"Audio engine resync, transport and gapless MP3 passed\n";return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
