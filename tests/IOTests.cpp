// SPDX-License-Identifier: AGPL-3.0-or-later
#include "../Source/ProjectIO.h"
#include "../Source/ExportSupport.h"
#include "../Source/SongStructures.h"
#include <iostream>
#include <set>
#include <stdexcept>
void check(bool b,const char* m){if(!b)throw std::runtime_error(m);}
void runImprovementIOTests();
void runAiTests();
void runStudioIOTests();
int runAiHttpTest(const juce::String&,bool);
int runAiModelsTest(const juce::String&,bool);
int main(int argc,char** argv){try{
    if(argc==3&&(juce::String(argv[1])=="--ai-models-test"||juce::String(argv[1])=="--ai-models-cancel"))return runAiModelsTest(argv[2],juce::String(argv[1])=="--ai-models-cancel");
    if(argc==3&&(juce::String(argv[1])=="--ai-http-test"||juce::String(argv[1])=="--ai-http-cancel"))return runAiHttpTest(argv[2],juce::String(argv[1])=="--ai-http-cancel");
    runImprovementIOTests();runAiTests();runStudioIOTests();
    // Saved, opened again and exported: the same MIDI file, whatever the style and the variation between sections; and the song as written comes back from the file too.
    for(int genre=0;genre<fga::numGenres;++genre){
        auto p=fga::newProject(genre);p.addPartTrack(1);p.addPartTrack(2);p.settings.variation=genre%5;p.settings.partsClear=genre%3!=0;p.settings.producer=genre%4!=3;p.settings.variationOf={genre%4-1,-1,genre%6-1};fga::generate(p,fga::Scope::song,0,0,4242u+(unsigned)genre);const double drawn=p.settings.humanize;p.settings.humanize=genre%2?1:0;fga::applyGlobalFeel(p,fga::humanizeFeel);p.aiRequests={{"2026-01-01 10:00","Ollama","qwen3:8b","una frase \"tra virgolette\"\nsu due righe"}};
        fga::Project back;check(fga::projectFromJson(juce::JSON::parse(juce::JSON::toString(fga::projectJson(p),false,17)),back).wasOk(),"a generated song opens again");
        check(fga::midiFile(back)==fga::midiFile(p),"saved, opened and exported: the same MIDI file");
        {bool roles=back.settings.producer==p.settings.producer,given=false;for(size_t ti=0;ti<p.tracks.size();++ti)for(size_t ci=0;ci<p.tracks[ti].clips.size();++ci){roles=roles&&back.tracks[ti].clips[ci].job==p.tracks[ti].clips[ci].job;given=given||p.tracks[ti].clips[ci].job>0;}
         check(roles&&given==p.settings.producer,"the roles of the band are saved with the song");}
        check(back.settings.partsClear==p.settings.partsClear&&back.settings.variationOf==p.settings.variationOf&&back.settings.variation==p.settings.variation&&back.aiRequests.size()==1&&back.aiRequests[0].prompt==p.aiRequests[0].prompt,"variation and requests are saved with the project");
        for(auto* q:{&p,&back}){q->settings.variation=2;q->settings.variationOf={-1,-1,-1};q->settings.humanize=drawn;fga::applyGlobalFeel(*q,fga::humanizeFeel);}
        check(fga::midiFile(back)==fga::midiFile(p),"the song as written comes back from a saved file as well");
    }
    {   // The MIDI file says what it is, and a structure goes from one song to another through its file.
        auto p=fga::newProject(2);p.settings.bpm=121.5;p.normalise();const auto bytes=fga::midiFile(p);const std::string file(bytes.begin(),bytes.end());
        check(file.find("Genre: "+fga::genres()[2]+" | Tempo: 121.5 BPM | Key: ")!=std::string::npos&&file.find("Chords: "+fga::chordNames(fga::resolveSectionHarmony(p,0))[0])!=std::string::npos,"genre, tempo, key and the chords of each section are written in the MIDI file");
        const auto text=fga::exportArrangementText(p);check(text.contains(juce::String(fga::genres()[2]))&&text.contains(" bars / battute)"),"the arrangement sheet lists genre, bars and chords");
        juce::TemporaryFile temp;const auto folder=temp.getFile();p.sections[1].energy=3;p.sections[1].dropGap=2;check(fga::saveStructure(p,"My: form/1",folder)&&fga::savedStructures(folder).size()==1,"a structure is saved under a legal file name");
        std::vector<fga::SongSection> form;check(fga::loadStructure(fga::savedStructures(folder)[0],form)&&form.size()==p.sections.size()&&form[1].energy==3&&form[1].dropGap==2&&form[1].name==p.sections[1].name,"a structure is read back as it was");
        const auto kept=form.size();for(const auto* bad:{"{}","{\"format\":\"fase-groove-structure\",\"sections\":[]}","{\"format\":\"fase-groove-structure\",\"sections\":[{\"type\":9,\"bars\":8,\"name\":\"x\"}]}","{\"format\":\"fase-groove-structure\",\"sections\":[{\"type\":1,\"bars\":0,\"name\":\"x\"}]}"})check(!fga::readStructure(juce::JSON::parse(bad),form)&&form.size()==kept,"a damaged structure is refused");
        folder.deleteRecursively();
    }
    {
        // New playback semantics require schema 5 so older builds reject rather
        // than silently dropping offsets, loop phase or the effective take feel.
        fga::Project p;p.normalise();p.tracks[0].freeTimeline=true;fga::Clip c;c.span=720;c.audioOffset=2;c.audioDuration=360;c.notes={{0,720,60,127,0}};c.feel={.72,.13,.29};p.tracks[0].clips={c};p.normalise();
        fga::Project loaded;auto json=fga::projectJson(p);check((int)json["version"]==5&&fga::projectFromJson(json,loaded).wasOk()&&loaded.tracks[0].clips==p.tracks[0].clips,"long audio regions and take feel round-trip without a silent clamp");
        p.tracks[0].clips[0].audioOffset=-1;p.tracks[0].clips[0].audioDuration=0;p.tracks[0].clips[0].loopLength=4;p.tracks[0].clips[0].loopPhase=2;p.tracks[0].clips[0].loopSource={{0,.5,60,100,0}};
        fga::rebuildClipLoop(p.tracks[0].clips[0],720);check(fga::projectFromJson(fga::projectJson(p),loaded).wasOk()&&loaded.tracks[0].clips==p.tracks[0].clips,"loop period and phase persist across save and reload");
        auto malformed=fga::projectJson(p);(*(*malformed["tracks"].getArray())[0]["clips"].getArray())[0].getDynamicObject()->setProperty("loopPhase",4);check(fga::projectFromJson(malformed,loaded).failed(),"invalid loop phase rejected");
        for(int version=1;version<=4;++version){fga::Project legacy;legacy.normalise();auto old=fga::projectJson(legacy);old.getDynamicObject()->setProperty("version",version);check(fga::projectFromJson(old,loaded).wasOk()&&loaded.tracks[0].clips[0].audioOffset<0&&loaded.tracks[0].clips[0].loopPhase==0&&loaded.tracks[0].clips[0].feel[0]<0,"legacy project schemas retain default playback semantics");}
    }
    {
        auto p=fga::newProject(1);auto& c=p.tracks[0].clips[1];c.loopLength=4;c.loopSource={{0,.5,60,90,0,true},{2,1./32.,24,100,0,false,true}};
        fga::rebuildClipLoop(c,p.clipLength(0,1));fga::Project back;
        check(fga::projectFromJson(fga::projectJson(p),back).wasOk()&&back.tracks[0].clips[1].loopSource==c.loopSource,"loop source reverse and keyswitch ownership round-trip");
        fga::rebuildClipLoop(back.tracks[0].clips[1],p.clipLength(0,1));check(back.tracks[0].clips[1].notes==c.notes,"loop rebuild after reload retains per-note flags");
        fga::ParameterAutomation lane;lane.slot=1;lane.index=0;lane.name="Threshold";lane.parameterId="threshold";lane.curve.enabled=true;lane.curve.locked=true;lane.curve.points={{0,.2,.4},{8,.8,0}};
        p.masterEffects.parameters={lane};p.enableReturnChains();p.returnEffects[0].parameters={lane};p.returnEffects[1].parameters={lane};
        check(fga::projectFromJson(fga::projectJson(p),back).wasOk()&&back.masterEffects.parameters[0].curve==lane.curve&&back.returnEffects[0].parameters[0].curve==lane.curve&&back.returnEffects[1].parameters[0].parameterId==lane.parameterId,"master and both return automation persist with locks, curves and parameter IDs");
        auto timed=back;check(timed.insertSection(0,{fga::Section::main,1,"Rack time edit"}),"insert section with rack automation");
        check(timed.masterEffects.parameters[0].curve.points.back().beat==12&&timed.returnEffects[0].parameters[0].curve.points.back().beat==12&&timed.returnEffects[1].parameters[0].curve.points.back().beat==12,"rack automation follows inserted musical time");
        {   // An added sub-bass part survives save and load; a file without it has none.
            auto v=fga::newProject(1);const int sub=v.addPartTrack(1);fga::Project back;
            check(sub>=0&&fga::projectFromJson(fga::projectJson(v),back).wasOk()&&back.tracks[(size_t)sub].part==1&&back.tracks[(size_t)sub].clips==v.tracks[(size_t)sub].clips,"a sub-bass part round-trips with its notes");
            {auto two=v;two.addPartTrack(2);const int last=two.addPartTrack(2);fga::generate(two);const auto kept=two.tracks[(size_t)last];two.deleteMidiTrack(last-1);fga::Project opened;
             check(fga::projectFromJson(fga::projectJson(two),opened).wasOk()&&opened.tracks[(size_t)last-1].partId==kept.partId&&kept.partId==1,"a part keeps its number in the file");
             fga::generate(opened);bool same=true;for(size_t ci=0;ci<kept.clips.size();++ci)same=same&&opened.tracks[(size_t)last-1].clips[ci].notes==kept.clips[ci].notes;check(same,"a counter melody left alone is the same after saving and opening");}
        }
        {   // VOCALS PRESENT round-trips; a file without it (older projects) loads it off.
            auto v=fga::newProject(1);v.settings.vocalsPresent=true;fga::Project back;
            check(fga::projectFromJson(fga::projectJson(v),back).wasOk()&&back.settings.vocalsPresent,"VOCALS PRESENT is saved and restored");
            auto json=fga::projectJson(v);json["settings"].getDynamicObject()->removeProperty("vocalsPresent");
            check(fga::projectFromJson(json,back).wasOk()&&!back.settings.vocalsPresent,"an older project opens with VOCALS PRESENT off");
        }
        {   // A pre-0.57.12 file: Keyswitch-profile keys saved without ownership flags are recognised by their exact
            // signature on load, so the next pass replaces them; a musical C0 played softer stays the musician's.
            auto old=fga::newProject(1);auto& t=old.tracks[0];t.instrument="plugin";t.articulation=2;
            old.tracks[0].clips[1].notes={{.97,1./32.,24,100,0,false,true},{1,.2,60,90,0},{3,.5,24,70,0}};
            auto json=fga::projectJson(old);json["tracks"][0]["clips"][1].getDynamicObject()->removeProperty("articulationKeys");
            fga::Project loaded;check(fga::projectFromJson(json,loaded).wasOk(),"legacy keyswitch project loads");
            const auto& n=loaded.tracks[0].clips[1].notes;
            check(n.size()==3&&n[0].articulationKey&&!n[1].articulationKey&&!n[2].articulationKey,"legacy keyswitches regain ownership; a musical C0 does not");
            fga::applyArticulation(loaded,0,1);int keys=0;for(const auto& x:loaded.tracks[0].clips[1].notes)keys+=x.articulationKey;
            check(keys==2,"a pass after loading a legacy file replaces its keyswitches instead of doubling them");
        }
        auto bad=fga::projectJson(p);bad["rackAutomation"]["master"][0].getDynamicObject()->setProperty("slot",0);check(fga::projectFromJson(bad,back).failed(),"rack automation rejects instrument targets");
    }
    {auto master=fga::newProject(1);fga::EffectSlot fx;fx.slot=2;fx.name="Master colour";fx.pluginName="Probe";fx.path="/Probe.vst3";fx.state="native-master-state";fx.bypassed=true;master.masterEffects.effects.push_back(fx);fga::Project loaded;auto json=fga::projectJson(master);
     check(fga::projectFromJson(json,loaded).wasOk()&&loaded.masterEffects.effects.size()==1&&loaded.masterEffects.effects[0].slot==2&&loaded.masterEffects.effects[0].state==fx.state&&loaded.masterEffects.effects[0].bypassed,"master effects, order, native state and bypass round-trip");
     auto* entries=json["masterEffects"].getArray();const auto duplicate=entries->getReference(0);entries->add(duplicate);check(fga::projectFromJson(json,loaded).failed(),"duplicate master effect slots are rejected");}

    {
        auto p=fga::newProject(0);p.settings.freeChords[0]=19;p.settings.manualChords[0]=true;p.settings.freeChords[1]=8;p.settings.manualChords[1]=false;
        fga::Project restored;auto json=fga::projectJson(p);check(fga::projectFromJson(json,restored).wasOk()&&restored.settings.manualChords[0]&&!restored.settings.manualChords[1],"manual versus preset chord ownership round-trips");
        auto legacy=juce::JSON::parse(juce::JSON::toString(json));legacy["settings"].getDynamicObject()->removeProperty("manualChords");check(fga::projectFromJson(legacy,restored).wasOk()&&restored.settings.manualChords[0]&&restored.settings.manualChords[1],"unknown legacy chromatic provenance is preserved conservatively");
        auto bad=juce::JSON::parse(juce::JSON::toString(json));bad["settings"]["manualChords"].getArray()->set(0,"not a bool");check(fga::projectFromJson(bad,restored).failed(),"malformed ownership mask rejected");
        p=fga::newProject(fga::technoGenre);auto generated=std::find_if(p.tracks[0].parameters.begin(),p.tracks[0].parameters.end(),[](const fga::ParameterAutomation& lane){return lane.generatedTone;});check(generated!=p.tracks[0].parameters.end(),"generated Tone fixture");
        check(fga::projectFromJson(fga::projectJson(p),restored).wasOk()&&restored.tracks[0].parameters[0].generatedTone,"generated Tone ownership round-trips");
        auto invalid=juce::JSON::parse(juce::JSON::toString(fga::projectJson(p)));invalid["tracks"][0]["parameterAutomation"][0].getDynamicObject()->setProperty("generatedTone",1);check(fga::projectFromJson(invalid,restored).failed(),"generated Tone flag must be boolean");
        invalid=juce::JSON::parse(juce::JSON::toString(fga::projectJson(p)));invalid["tracks"][0]["parameterAutomation"][0].getDynamicObject()->setProperty("index",1);check(fga::projectFromJson(invalid,restored).failed(),"generated Tone ownership cannot target another parameter");
        auto old=juce::JSON::parse(juce::JSON::toString(fga::projectJson(p)));for(auto& lane:*old["tracks"][0]["parameterAutomation"].getArray())lane.getDynamicObject()->removeProperty("generatedTone");check(fga::projectFromJson(old,restored).wasOk()&&!restored.tracks[0].parameters[0].generatedTone,"legacy automation remains user-owned");
    }
    {auto p=fga::newProject(0);p.settings.stringsMode=1;fga::applyInstrumentChange(p,2,false);p.tracks[2].clips[0].locked=true;p.settings.stringsMode=0;
        fga::Project loaded;check(fga::projectFromJson(fga::projectJson(p),loaded).wasOk()&&loaded.tracks[2].clips[0]==p.tracks[2].clips[0],"Strings take style and locked notes survive save/load independently of the new global default");
        loaded.tracks[2].clips[0].locked=false;fga::applyInstrumentChange(loaded,2,false);check(loaded.tracks[2].clips[0].notes.empty(),"a saved change from Pad to Off is applied after unlocking");
        auto legacy=fga::projectJson(p);for(auto& c:*legacy["tracks"][2]["clips"].getArray())c.getDynamicObject()->removeProperty("stringsStyle");check(fga::projectFromJson(legacy,loaded).wasOk()&&loaded.tracks[2].clips[0].stringsStyleAtGeneration==0,"legacy Strings take metadata migrates from its saved default without changing MIDI");
        auto invalid=fga::projectJson(p);invalid["tracks"][2]["clips"][0].getDynamicObject()->setProperty("stringsStyle",1.5);check(fga::projectFromJson(invalid,loaded).failed(),"malformed Strings take style rejected");}
    for(int genre:{fga::deepHouseGenre,fga::technoGenre,fga::electroHouseGenre}){
        auto p=fga::newProject(genre);fga::Project loaded;
        check(fga::projectFromJson(fga::projectJson(p),loaded).wasOk()&&loaded.settings.genre==genre,"house/techno style IDs round-trip");
        for(int ti:{0,1,2,3,fga::leadTrack})check(loaded.tracks[(size_t)ti].clips==p.tracks[(size_t)ti].clips,"style MIDI and omitted piano persist exactly");
    }

    {
        auto vocal=fga::newProject(4);const int index=vocal.addVocalChopsTrack();fga::Project loaded;
        check(fga::projectFromJson(fga::projectJson(vocal),loaded).wasOk()&&loaded.tracks[(size_t)index].vocalChops&&loaded.tracks[(size_t)index].clips==vocal.tracks[(size_t)index].clips,"vocal generator role, seeds and MIDI round trip");
        auto legacy=fga::projectJson(vocal);legacy["tracks"].getArray()->getReference(index).getDynamicObject()->removeProperty("vocalChops");
        check(fga::projectFromJson(legacy,loaded).wasOk()&&!loaded.tracks[(size_t)index].vocalChops,"legacy manual MIDI remains manual");
        vocal.tracks[0].vocalChops=true;vocal.normalise();check(!vocal.tracks[0].vocalChops,"vocal role cannot replace fixed instrument routing");
    }
    {
        auto project=fga::newProject(19);while(project.tracks.size()<fga::maxTracks)project.addMidiTrack();
        for(auto& track:project.tracks)for(auto& c:track.clips)c.notes.clear();
        for(auto& track:project.tracks)track.clips[0].notes={{0,.5,60,100,0}};
        auto bytes=fga::midiFile(project);juce::MemoryInputStream stream(bytes.data(),bytes.size(),false);juce::MidiFile midi;check(midi.readFrom(stream),"read multi-port MIDI export");
        std::set<std::pair<int,int>> melodic;int melodicTracks=0;
        for(int ti=1;ti<midi.getNumTracks();++ti){int port=0;for(int i=0;i<midi.getTrack(ti)->getNumEvents();++i){const auto& message=midi.getTrack(ti)->getEventPointer(i)->message;
            if(message.isMetaEvent()&&message.getMetaEventType()==0x21&&message.getMetaEventLength()==1)port=message.getMetaEventData()[0];
            if(message.isNoteOn()&&message.getChannel()!=10){++melodicTracks;check(melodic.insert({port,message.getChannel()}).second,"melodic tracks never share a MIDI port/channel");break;}
        }}check(melodicTracks==19&&melodic.size()==19,"all 19 melodic instruments are separately routed");
        auto file=juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("fga-midi-budget",".mid");
        struct Cleanup{juce::File file;~Cleanup(){file.deleteFile();}} cleanup{file};auto small=fga::midiFile(project,0);file.replaceWithData(small.data(),small.size());
        fga::Clip imported;imported.notes={{2,1,71,80,0}};const auto previous=imported.notes;
        check(fga::importMidi(file,imported,4,0).failed()&&imported.notes==previous,"MIDI budget failure keeps the original clip");check(fga::importMidi(file,imported,4,1).wasOk()&&imported.notes.size()==1,"MIDI import obeys the remaining project note budget");
        auto oversized=fga::newProject(1);oversized.tracks[0].clips[0].notes.assign(fga::maxProjectNotes+1,{0,1,60,100,0});file.replaceWithText("KEEP");check(fga::saveProject(oversized,file).failed()&&file.loadFileAsString()=="KEEP","oversized project cannot replace a readable destination");
    }

    {auto project=fga::newProject(72);auto& track=project.tracks[4];track.instrument="sample";track.instrumentPath="drum-fixture.wav";track.sampler.mode=1;track.clips[0].notes={{0,.25,36,100,0},{.5,.25,37,100,0}};project.normalise();fga::Project loaded;check(track.clips[0].notes[1].pitch==37&&fga::projectFromJson(fga::projectJson(project),loaded).wasOk()&&loaded.tracks[4].clips[0].notes[1].pitch==37,"sample drum MIDI pitches survive normalisation, recording and project round-trip outside slice mode");track.instrument="internal";project.normalise();check(track.clips[0].notes[0].pitch==track.clips[0].notes[1].pitch,"built-in drum guides keep their existing fixed MIDI mapping");}

    {
        auto original=fga::newProject(1);int ti=original.addMidiTrack();original.tracks[(size_t)ti].name="MIDI – melodia";original.tracks[(size_t)ti].clips[0].notes={{2,.75,74,103,0}};original.tracks[(size_t)ti].instrument="sample";original.tracks[(size_t)ti].instrumentPath="melody.wav";original.tracks[fga::leadTrack].engine.globalOctave=-1;
        const auto json=juce::JSON::toString(fga::projectJson(original),false,17);fga::Project loaded;
        check(fga::projectFromJson(juce::JSON::parse(json),loaded).wasOk(),"manual track project loads");
        check(juce::JSON::toString(fga::projectJson(loaded),false,17)==json,"manual notes, renamed tracks, routing and global Lead octave round-trip exactly");
    }
    auto p=fga::newProject(6);p.name="Garage – progetto";p.tracks[0].clips[0].notes.push_back({.125,1.375,65,117,2});p.tracks[0].clips[0].notes.push_back({.000012345678901234567,1./960.,110,87,0});p.tracks[2].locked=true;p.tracks[1].instrument="plugin";p.tracks[1].instrumentPath="/not/installed/Test.vst3";p.tracks[1].instrumentState="0123-state";p.tracks[5].gain=.317;p.tracks[5].pan=-.23;p.loop=true;p.loopStart=32;p.loopEnd=96;p.settings.guitarLead=true;p.tracks[3].engine.laneShift[5]=23;p.tracks[3].engine.laneVolume[5]=.37;p.tracks[3].engine.laneOctave[1]=-1;p.tracks[3].engine.laneMute[8]=true;p.tracks[0].engine.pattern=12;p.tracks[0].engine.gate=.78;p.tracks[0].engine.reverb=.37;p.settings.chordSteps=8;p.tracks[0].engine.inversions[2]=-2;p.tracks[0].engine.userRight[3]='X';p.tracks[0].engine.userVelRight[3]=89;p.tracks[0].engine.velocityOrder={3,2,1,0};p.tracks[0].engine.segmentLocked[1]=true;p.tracks[0].engine.riffSeed=987;p.tracks[0].engine.humanizeSeed=456;p.tracks[0].engine.pumpRate=2;p.tracks[0].engine.pedalCC=true;p.normalise();
    fga::generate(p,fga::Scope::clip,1,1,4951);
    // Loop state persists: an active selection loop and a removed loop both round-trip.
    for(int state=0;state<3;++state){auto l=p;if(state==0)l.setLoopRegion(8,24);else if(state==1){l.setLoopRegion(8,24);l.toggleLoopRegion(8,24);}else{l.setLoopRegion(8,24);l.toggleLoop();}
        fga::Project back;check(fga::projectFromJson(juce::JSON::parse(juce::JSON::toString(fga::projectJson(l),false,17)),back).wasOk(),"loop JSON parse");
        check(back.loop==l.loop&&back.loopStart==l.loopStart&&back.loopEnd==l.loopEnd,"loop on, removed and off states persist");}
    check(p.tracks[1].clips[1].motifSeed!=0,"regenerated motif present before save");
    p.tracks[4].volume.enabled=true;p.tracks[4].volume.points={{0,1,.5},{17.25,.3,-.8},{p.length(),0,0}};
    auto text=juce::JSON::toString(fga::projectJson(p),false,17);auto json=juce::JSON::parse(text);fga::Project restored;auto r=fga::projectFromJson(json,restored);check(r.wasOk(),"JSON parse");auto round=juce::JSON::toString(fga::projectJson(restored),false,17);if(round!=text){int diff=0;while(diff<std::min(round.length(),text.length())&&round[diff]==text[diff])++diff;std::cerr<<"round-trip difference at "<<diff<<"\noriginal: "<<text.substring(std::max(0,diff-70),diff+160)<<"\nrestored: "<<round.substring(std::max(0,diff-70),diff+160)<<"\n";}check(round==text,"stable project round trip");int stringNotes=0;for(const auto& c:restored.tracks[2].clips)stringNotes+=(int)c.notes.size();check(stringNotes>0&&restored.settings.stringsMode==p.settings.stringsMode&&restored.tracks[2].instrument=="internal","strings notes and style survive save and reload");for(size_t ti=0;ti<p.tracks.size();++ti)for(size_t si=0;si<p.sections.size();++si){const auto& original=p.tracks[ti].clips[si].notes;const auto& loaded=restored.tracks[ti].clips[si].notes;check(original.size()==loaded.size(),"note count preserved");for(size_t ni=0;ni<original.size();++ni)check(std::abs(original[ni].start-loaded[ni].start)<1e-12&&std::abs(original[ni].length-loaded[ni].length)<1e-12,"sub-tick timing preserved");}
    {auto edited=p;const double split=8;check(edited.splitClip(0,0,split)>=0,"independent timeline split");const int moved=edited.moveClip(0,1,0,edited.length()+4,false);check(moved>=0,"independent timeline move");auto json=fga::projectJson(edited);check((int)json["version"]==5,"edited musical takes use version 5");fga::Project loaded;check(fga::projectFromJson(json,loaded).wasOk(),"load version 5 timeline");check(loaded.tracks[0].freeTimeline&&loaded.tracks[0].clips==edited.tracks[0].clips&&fga::midiFile(loaded)==fga::midiFile(edited),"independent positions MIDI and loop sources persist");
    while(!edited.tracks[0].clips.empty())edited.deleteClip(0,0);check(fga::projectFromJson(fga::projectJson(edited),loaded).wasOk()&&loaded.tracks[0].clips.empty(),"empty edited track persists");}
    auto tmp=juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("arranger-io-tests","",false);tmp.createDirectory();auto file=tmp.getChildFile("song.fga");check(fga::saveProject(p,file).wasOk(),"atomic save");check(fga::loadProject(file,restored).wasOk(),"load");
    auto bytes=fga::midiFile(p,0);auto midi=tmp.getChildFile("piano.mid");midi.replaceWithData(bytes.data(),bytes.size());fga::Clip imported;check(fga::importMidi(midi,imported,p.length()).wasOk(),"MIDI import");size_t expected=0;for(const auto& c:p.tracks[0].clips)expected+=c.notes.size();check(imported.notes.size()>expected*.95,"MIDI matched note pairs");
    check(fga::projectFromJson(juce::var(),restored).failed(),"invalid format rejected");json.getDynamicObject()->setProperty("version",999);check(fga::projectFromJson(json,restored).failed(),"future schema rejected");json=juce::JSON::parse(text);json.getDynamicObject()->setProperty("tracks",juce::Array<juce::var>());check(fga::projectFromJson(json,restored).failed(),"missing tracks rejected");
    auto musical=p;auto loadedTake=restored;check(fga::projectFromJson(json=fga::projectJson(p),loadedTake).wasOk(),"reload musical take");fga::generate(musical,fga::Scope::clip,1,1);fga::generate(loadedTake,fga::Scope::clip,1,1);check(musical.tracks[1].clips[1]==loadedTake.tracks[1].clips[1],"saved musical take renders identically after loading");
    auto legacy=fga::projectJson(p);for(auto& track:*legacy["tracks"].getArray())for(auto& clip:*track["clips"].getArray())clip.getDynamicObject()->removeProperty("motifSeed");for(auto& track:*legacy["tracks"].getArray())track.getDynamicObject()->removeProperty("volumeAutomation");check(fga::projectFromJson(legacy,restored).wasOk()&&!restored.tracks[4].volume.enabled&&restored.tracks[4].volume.points.empty(),"old projects load with bypassed empty automation");
    {
        // An older project (no pan, master or plugin lanes) saves exactly as before; the new lanes round-trip.
        auto bare=p;for(auto& t:bare.tracks){t.panAutomation={};t.parameters.clear();}   /* (the generated Tone riser is a lane that is used) */auto plain=juce::JSON::toString(fga::projectJson(bare),false,17);check(!plain.contains("panAutomation")&&!plain.contains("parameterAutomation")&&!plain.contains("masterAutomation"),"unused lanes are not written");
        auto lanes=p;lanes.tracks[1].panAutomation.enabled=true;lanes.tracks[1].panAutomation.points={{0,.2,.3},{8,.9,0}};lanes.masterAutomation.enabled=true;lanes.masterAutomation.points={{4,1.2,-.4}};
        fga::ParameterAutomation lane;lane.slot=1;lane.index=7;lane.name="Filter – cutoff";lane.curve.enabled=true;lane.curve.points={{2,.1,0},{6,.6,.5}};lanes.tracks[2].parameters.push_back(lane);
        auto saved=juce::JSON::toString(fga::projectJson(lanes),false,17);fga::Project back;check(fga::projectFromJson(juce::JSON::parse(saved),back).wasOk(),"automation lanes parse");
        const auto& b=back.tracks[2].parameters;check(back.tracks[1].panAutomation.enabled&&back.tracks[1].panAutomation.points.size()==2&&back.tracks[1].panAutomation.points[0].curve==.3&&back.masterAutomation.points.size()==1&&back.masterAutomation.points[0].value==1.2
              &&b.size()==1&&b[0].slot==1&&b[0].index==7&&b[0].name==lane.name&&b[0].curve.points[1].curve==.5,"pan, master and plugin lanes round-trip");
        check(juce::JSON::toString(fga::projectJson(back),false,17)==saved,"automation lanes save identically after loading");
        auto bad=juce::JSON::parse(saved);bad["tracks"][2].getDynamicObject()->setProperty("parameterAutomation",juce::var("x"));check(fga::projectFromJson(bad,back).failed(),"invalid plugin automation rejected");
    }
    {auto source=fga::projectJson(p);auto* list=source["tracks"].getArray();while(list->size()>3)list->removeLast();fga::Project migrated;check(fga::projectFromJson(source,migrated).wasOk()&&migrated.tracks.size()==fga::trackCount,"short legacy projects migrate to stable slots");check(migrated.tracks[0].clips==p.tracks[0].clips&&migrated.tracks[0].instrumentState==p.tracks[0].instrumentState,"legacy migration preserves existing MIDI and plugin state");for(int t=3;t<fga::legacyTrackCount;++t){check(migrated.tracks[(size_t)t].mute,"missing legacy slots start silent");for(const auto& clip:migrated.tracks[(size_t)t].clips)check(clip.notes.empty(),"migration never generates extra MIDI");}}
    {auto source=fga::projectJson(p);auto only=source["tracks"][3];source.getDynamicObject()->setProperty("tracks",juce::Array<juce::var>{only});fga::Project sparse;check(fga::projectFromJson(source,sparse).wasOk()&&sparse.tracks[3].clips==p.tracks[3].clips&&sparse.tracks[0].mute,"sparse legacy migration preserves explicit guitar slot");source.getDynamicObject()->setProperty("tracks",juce::Array<juce::var>{only,only});check(fga::projectFromJson(source,sparse).failed(),"ambiguous duplicate legacy slot is rejected");}
    {fga::EffectSlot fx;fx.path="/fx/Spring.vst3";fx.pluginId="<PLUGIN/>";fx.state="fx-state";fx.pluginName="Spring";fx.name="Voice spring";p.tracks[2].effects.push_back(fx);auto second=fx;second.slot=4;second.name="Second spring";second.bypassed=true;p.tracks[2].effects.push_back(second);check(fga::projectFromJson(fga::projectJson(p),restored).wasOk()&&restored.tracks[2].effects.size()==2&&restored.tracks[2].effects[1].slot==4&&restored.tracks[2].effects[1].bypassed&&restored.tracks[2].effects[0].name==fx.name&&restored.tracks[2].effects[0].state==fx.state&&restored.tracks[0].effects.empty(),"effect chain persists names, instance IDs, order, bypass and states");
        auto legacy=fga::projectJson(p);auto a=legacy["tracks"][2];a.getDynamicObject()->removeProperty("effects");a.getDynamicObject()->setProperty("effectPath","/fx/Old.vst3");a.getDynamicObject()->setProperty("effectId","<PLUGIN name=\"Legacy spring\"/>");a.getDynamicObject()->setProperty("effectState","old-state");check(fga::projectFromJson(legacy,restored).wasOk()&&restored.tracks[2].effects.size()==1&&restored.tracks[2].effects[0].slot==1&&restored.tracks[2].effects[0].state=="old-state","legacy single insert migrates to the first stable effect slot");
        auto invalid=fga::projectJson(p);invalid["tracks"][2]["effects"][1].getDynamicObject()->setProperty("slot",1);const auto before=juce::JSON::toString(fga::projectJson(restored));check(fga::projectFromJson(invalid,restored).failed()&&juce::JSON::toString(fga::projectJson(restored))==before,"duplicate effect IDs are rejected atomically");auto badLane=fga::projectJson(p);auto lane=fga::projectJson(p)["tracks"][2];juce::DynamicObject::Ptr data=new juce::DynamicObject();data->setProperty("slot",99);data->setProperty("index",0);data->setProperty("points",juce::Array<juce::var>{});lane.getDynamicObject()->setProperty("parameterAutomation",juce::Array<juce::var>{juce::var(data.get())});check(fga::projectFromJson(badLane,restored).wasOk(),"valid chain remains loadable");badLane["tracks"][2].getDynamicObject()->setProperty("parameterAutomation",lane["parameterAutomation"]);check(fga::projectFromJson(badLane,restored).failed(),"invalid automation targets never redirect to a valid instance");}

    {
        auto legacy=fga::projectJson(p);legacy["tracks"].getArray()->remove(fga::leadTrack);
        fga::Project loaded;check(fga::projectFromJson(legacy,loaded).wasOk(),"Legacy seventeen-track projects still load");
        check(loaded.tracks.size()==fga::trackCount&&loaded.tracks[fga::leadTrack].name=="Lead","Legacy project appends Lead without renumbering tracks");
        const auto upgraded=fga::projectJson(loaded);
        for(int t=0;t<fga::legacyTrackCount;++t)check(juce::JSON::toString(upgraded["tracks"][t],false,17)==juce::JSON::toString(legacy["tracks"][t],false,17),"Legacy notes, routing, effects and automation are preserved");
        for(const auto& c:loaded.tracks[fga::leadTrack].clips)check(c.notes.empty(),"Loading an old project does not add notes to its mix");
        loaded.tracks[fga::leadTrack].instrument="plugin";loaded.tracks[fga::leadTrack].instrumentPath="/lead/Lead.vst3";loaded.tracks[fga::leadTrack].instrumentState="lead-state";loaded.tracks[fga::leadTrack].engine.laneShift[4]=12.5;
        fga::Project back;check(fga::projectFromJson(fga::projectJson(loaded),back).wasOk()&&back.tracks[fga::leadTrack].instrumentState=="lead-state"&&back.tracks[fga::leadTrack].engine.laneShift[4]==12.5,"Lead routing and lane settings round-trip");
    }
    {
        auto named=fga::newProject(1);named.tracks[0].clips[0].name="Riff A";named.tracks[4].clips[1].name="Fill";auto json=fga::projectJson(named);fga::Project loaded;
        check(fga::projectFromJson(json,loaded).wasOk()&&loaded.tracks[0].clips[0].name=="Riff A"&&loaded.tracks[4].clips[1].name=="Fill"&&loaded.tracks[0].clips[0]==named.tracks[0].clips[0],"custom clip names round-trip");
        check(juce::JSON::toString(json).contains("Riff A")&&!juce::JSON::toString(fga::projectJson(fga::newProject(1))).contains("Riff A"),"empty clip names stay omitted");
        auto legacy=juce::JSON::parse(juce::JSON::toString(json));(*(*legacy["tracks"].getArray())[0]["clips"].getArray())[0].getDynamicObject()->removeProperty("name");
        check(fga::projectFromJson(legacy,loaded).wasOk()&&loaded.tracks[0].clips[0].name.empty()&&loaded.tracks[4].clips[1].name=="Fill","projects saved before clip names still load");
        (*(*json["tracks"].getArray())[0]["clips"].getArray())[0].getDynamicObject()->setProperty("name",12);check(fga::projectFromJson(json,loaded).failed(),"a non-text clip name is rejected");
    }
    {auto timed=fga::newProject(1);timed.settings.bpm=120;timed.settings.targetEnabled=true;timed.settings.targetSeconds=210;timed.normalise();fga::Project back;auto json=fga::projectJson(timed);check(fga::projectFromJson(json,back).wasOk()&&back.settings.targetEnabled&&back.settings.targetSeconds==210&&back.settings.targetToleranceSeconds==5&&!juce::JSON::toString(json).contains("targetToleranceSeconds")&&std::abs(fga::targetBeat(back)-420)<1e-6,"target duration follows tempo and keeps the five-second tolerance");
     auto legacy=juce::JSON::parse(juce::JSON::toString(json));legacy["settings"].getDynamicObject()->removeProperty("targetSeconds");check(fga::projectFromJson(legacy,back).wasOk()&&!back.settings.targetEnabled&&back.settings.targetToleranceSeconds==5,"older projects have no target");
     auto bad=juce::JSON::parse(juce::JSON::toString(fga::projectJson(timed)));bad["settings"].getDynamicObject()->setProperty("targetSeconds",-3);check(fga::projectFromJson(bad,back).failed(),"an impossible target is rejected");
     auto fit=fga::newProject(1);fit.sections={{fga::Section::main,30,"Main"}};fit.settings.bpm=120;fit.settings.targetEnabled=true;fit.settings.targetSeconds=60;fit.settings.targetToleranceSeconds=5;fit.normalise();check(fga::targetFit(fit)==fga::TargetFit::within,"a song inside the tolerance is on target");
     fit.sections={{fga::Section::main,32,"Main"}};fit.normalise();check(fga::targetFit(fit)==fga::TargetFit::within,"four seconds over a five-second tolerance is still on target");
     fit.sections={{fga::Section::main,28,"Main"}};fit.normalise();check(fga::targetFit(fit)==fga::TargetFit::within,"four seconds under a five-second tolerance is still on target");
     fit.sections={{fga::Section::main,33,"Main"}};fit.normalise();check(fga::targetFit(fit)==fga::TargetFit::above,"six seconds over the tolerance is too long");
     fit.sections={{fga::Section::main,27,"Main"}};fit.normalise();check(fga::targetFit(fit)==fga::TargetFit::below,"six seconds under the tolerance is too short");
     fit.sections={{fga::Section::main,30,"Main"}};fit.settings.targetToleranceSeconds=0;fit.normalise();check(fga::targetFit(fit)==fga::TargetFit::within,"zero tolerance accepts the exact length");
     fit.sections={{fga::Section::main,31,"Main"}};fit.normalise();check(fga::targetFit(fit)==fga::TargetFit::above,"zero tolerance rejects any overrun");
     fit.settings.targetEnabled=false;check(fga::targetFit(fit)==fga::TargetFit::off,"a disabled target has no fit");
     fit.settings.targetEnabled=true;fit.settings.targetToleranceSeconds=0;auto exact=fga::projectJson(fit);check(juce::JSON::toString(exact).contains("targetToleranceSeconds")&&fga::projectFromJson(exact,back).wasOk()&&back.settings.targetToleranceSeconds==0,"an exact tolerance is saved and loaded");
     exact["settings"].getDynamicObject()->removeProperty("targetToleranceSeconds");check(fga::projectFromJson(exact,back).wasOk()&&back.settings.targetToleranceSeconds==5,"a project without a tolerance uses five seconds");
     exact["settings"].getDynamicObject()->setProperty("targetToleranceSeconds",-1);check(fga::projectFromJson(exact,back).failed(),"a negative tolerance is rejected");}
    // A song opened again is the song that was saved: APPLY on one of its tracks gives back the same notes (to a millionth of a beat: the file is text).
    for(int genre:{0,1,7,11,14,15}){auto song=fga::newProject(genre);fga::generateNewTake(song,fga::Scope::song,0,0,40961u+(unsigned)genre);fga::Project opened;
        check(fga::projectFromJson(juce::JSON::parse(juce::JSON::toString(fga::projectJson(song),false,17)),opened).wasOk(),"a generated song opens again");
        for(int track:{0,1,2,3,8,fga::leadTrack}){auto again=opened;fga::generate(again,fga::Scope::track,track,0,0);
            for(size_t ci=0;ci<song.tracks[(size_t)track].clips.size();++ci){const auto& was=song.tracks[(size_t)track].clips[ci].notes;const auto& now=again.tracks[(size_t)track].clips[ci].notes;
                check(std::equal(was.begin(),was.end(),now.begin(),now.end(),[](const fga::Note& a,const fga::Note& b){return a.pitch==b.pitch&&a.velocity==b.velocity&&std::abs(a.start-b.start)<1e-6&&std::abs(a.length-b.length)<1e-6;}),"APPLY after opening a project keeps the notes of the track");}}}
    tmp.deleteRecursively();std::cout<<"Project persistence, schema validation and MIDI import passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
