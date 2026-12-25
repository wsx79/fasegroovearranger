// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Branding.h"
#include "MainComponent.h"
#include "UiText.h"
#include "CircleOfFifths.h"
#include "core/ElectronicStyles.h"
#include "../ThirdParty/fasegroovepiano/Source/engine/GrooveEngine.h"
#include "../ThirdParty/fasegroovepiano/Source/engine/HarmonyAnalyzer.h"
namespace fga {
namespace {
sgk::GrooveSettings sectionPianoSettings(const MainComponent& m){Clip context;context.position=m.project.sectionStart(m.selectedSection);return pianoEngineSettings(m.project,m.selectedTrack,m.clip().seed,m.clip().motifSeed,&context);}
sgk::GroovePattern playingPattern(const MainComponent& m){auto s=sectionPianoSettings(m);return sgk::applySegmentOrder(sgk::GrooveEngine::basePattern(s),s.segmentOrder);}
// DEVELOP: an answer to a written theme, in the next clip of the track. The opening keeps the
// theme's characteristic attack (rhythm and contour, moved with the harmony); the second half
// varies (A same contour, B answered an eighth later, C mirrored); the last note lands on a tone
// of the chord it meets. Everything snaps to the scale of the harmony it falls on.
std::vector<Note> developTheme(const Project& p,int track,int fromClip,std::vector<Note> theme,int variant,int& toClip){
    toClip=-1;if(!juce::isPositiveAndBelow(track,(int)p.tracks.size()))return {};const auto& t=p.tracks[(size_t)track];if(fromClip<0||fromClip+1>=(int)t.clips.size()||theme.empty())return {};
    toClip=fromClip+1;std::sort(theme.begin(),theme.end(),[](const Note& a,const Note& b){return a.start<b.start;});
    const double from=p.clipStart(track,fromClip),to=p.clipStart(track,toClip),room=p.clipLength(track,toClip);
    auto harmony=[&](double beat){return activeHarmony(p,std::max(0,p.sectionAtBeat(beat)));};
    auto scalePcs=[&](double beat){const auto s=harmony(beat);std::array<bool,12> in{};for(int d=0;d<7;++d)in[(size_t)sgk::buildChord(s.key,s.scale,d,sgk::Extension::triad).rootPc]=true;return in;};
    auto snap=[&](int pitch,double beat){const auto in=scalePcs(beat);for(int k:{0,-1,1,-2,2}){const int q=pitch+k;if(in[(size_t)(((q%12)+12)%12)])return q;}return pitch;};
    const auto a=chordAtBeat(harmony(from+theme[0].start),from+theme[0].start),b=chordAtBeat(harmony(to+theme[0].start),to+theme[0].start);
    int shift=((b.rootPc-a.rootPc)%12+12)%12;if(shift>6)shift-=12;
    std::vector<Note> out;const size_t half=std::max<size_t>(1,theme.size()/2);
    // Fold by octaves into the keyboard range: the pitch class (and so the scale) is kept, a clamp would not keep it.
    auto fold=[](int pitch){while(pitch>108)pitch-=12;while(pitch<24)pitch+=12;return pitch;};
    int previous=theme[0].pitch+shift;   // the mirrored line steps from the last pitch it produced, kept or not
    for(size_t i=0;i<theme.size();++i){Note n=theme[i];n.pitch+=shift;
        if(i>=half){if(variant==1)n.start+=.5;if(variant==2&&i>0){const int step=theme[i].pitch-theme[i-1].pitch;n.pitch=previous-step;}}
        n.pitch=fold(snap(fold(n.pitch),to+n.start));previous=n.pitch;
        if(n.start>=room-1./16.)continue;   // past the end of the destination clip
        n.length=std::min(n.length,room-n.start);out.push_back(n);}
    if(!out.empty()){auto& last=out.back();const auto chord=chordAtBeat(harmony(to+last.start),to+last.start);int best=last.pitch,distance=99;
        for(int k=-6;k<=6;++k){const int q=last.pitch+k;const int iv=((q-chord.rootPc)%12+12)%12;if((iv==0||iv==chord.third||iv==chord.fifth)&&std::abs(k)<distance&&(variant==0||k!=0)){distance=std::abs(k);best=q;}}
        last.pitch=fold(best);}
    return out;   // may be empty: the destination clip is too short for any of the theme
}
class MusicalTools:public juce::Component {
public:
    void commitForTest(){commit();}
    MusicalTools(MainComponent& m,int type):owner(&m),kind(type),source(playingPattern(m)),seed((std::uint32_t)juce::Random::getSystemRandom().nextInt()){
        setLookAndFeel(&theme);for(juce::Component* c:std::initializer_list<juce::Component*>{&a,&b,&amount,&keepRhythm,&keepHarmony,&apply,&hearA,&hearB,&close,&report,&circle})addAndMakeVisible(c);
        for(auto* c:{&a,&b})c->setTooltip(controlTip(type==1?"DNA":type==2?"MORPH":type==3?"A/B":"VARIANTS"));
        keepRhythm.setButtonText(tr("Keep rhythm"));keepHarmony.setButtonText(tr("Keep harmony"));keepHarmony.setToggleState(true,juce::dontSendNotification);
        apply.setButtonText(tr("KEEP"));close.setButtonText(tr("CLOSE"));hearA.setButtonText("A");hearB.setButtonText("B");
        amount.setRange(0,100,1);amount.setValue(50,juce::dontSendNotification);amount.setTextValueSuffix(" %");amount.setTooltip(controlTip("MORPH"));
        hearA.setTooltip(tr("PREVIEW"));hearB.setTooltip(tr("PREVIEW"));close.setTooltip(tr("CLOSE"));apply.setTooltip(tr("Settings apply on the next generation; the MIDI already written stays editable."));keepRhythm.setTooltip(tr("Keep rhythm"));keepHarmony.setTooltip(tr("Keep harmony"));
        report.setMultiLine(true);report.setReadOnly(true);report.setColour(juce::TextEditor::backgroundColourId,Palette::field);
        if(type==1){title="DNA";for(int i=0;i<sgk::numIntentions;++i)a.addItem(tr(sgk::intentionName(i)),i+1);}
        if(type==2){title="MORPH";for(size_t i=0;i<sgk::groovePatterns().size();++i)a.addItem(juce::String::fromUTF8(sgk::groovePatterns()[i].name.c_str()),(int)i+1);}
        if(type==3){title="A/B";for(int i=0;i<sgk::numVoicings;++i){a.addItem(tr(sgk::voicingName(i)),i+1);b.addItem(tr(sgk::voicingName(i)),i+1);}a.setSelectedId(m.project.settings.voicing+1,juce::dontSendNotification);b.setSelectedId((m.project.settings.voicing+1)%sgk::numVoicings+1,juce::dontSendNotification);}
        if(type==4){title="VARIANTS";variants=sgk::GrooveEngine::progressionVariants(sectionPianoSettings(m));for(size_t i=0;i<variants.size();++i)a.addItem(tr(variants[i].name),(int)i+1);}
        if(type==9){title="DEVELOP";a.addItem(tr("A: same opening, new ending on the next chord"),1);a.addItem(tr("B: the answer comes an eighth later"),2);a.addItem(tr("C: mirrored contour in the second half"),3);
            const auto& c=m.clip();for(int i:m.selectedNoteIndices())if(i>=0&&i<(int)c.notes.size())themeNotes.push_back(c.notes[(size_t)i]);if(themeNotes.empty())themeNotes=c.notes;themeSession=m.project.tracks[(size_t)m.selectedTrack].sessionId;themeClip=m.clipIndex();}
        if(type==5){title="CIRCLE OF FIFTHS";circle.setFamilyFont(true);circle.setFreeMode(true);circle.onPick=[this](int root,bool minor){if(!owner)return;owner->checkpoint();auto s=resolveSectionHarmony(owner->project,owner->selectedSection);const bool modeMinor=sgk::scaleIsMinor(s.scale);s.key=root;if(minor!=modeMinor)s.scale=minor?2:0;storeHarmony(owner->project,owner->selectedSection,s);owner->changed(false);updateCircle();};circle.onMoveChord=[this](int slot,int degree,int root,bool minor){if(!owner)return;auto s=resolveSectionHarmony(owner->project,owner->selectedSection);if(slot<0||slot>=s.chordCount)return;owner->checkpoint();if(degree>=0){s.degrees[(size_t)slot]=degree;s.freeChords[(size_t)slot]=-1;s.manualChords[(size_t)slot]=false;}else{s.freeChords[(size_t)slot]=sgk::freeChordCode(root-s.key,minor);s.manualChords[(size_t)slot]=true;}storeHarmony(owner->project,owner->selectedSection,s);owner->changed(false);updateCircle();};updateCircle();}
        if(a.getSelectedId()==0)a.setSelectedId(1,juce::dontSendNotification);
        a.onChange=[this]{chosenVoice=a.getSelectedItemIndex();chosenB=false;updateReport();};b.onChange=[this]{chosenVoice=b.getSelectedItemIndex();chosenB=true;updateReport();};amount.onValueChange=[this]{updateReport();};
        apply.onClick=[this]{commit();};hearA.onClick=[this]{if(kind==9){if(!owner)return;int to=-1;const int track=owner->trackForSession(themeSession);const auto answer=developTheme(owner->project,track,themeClip,themeNotes,a.getSelectedItemIndex(),to);if(to>=0&&!answer.empty())owner->audio.playSelectedNotes(track,answer,owner->project.clipStart(track,to),false);return;}audition(a.getSelectedItemIndex());};hearB.onClick=[this]{audition(b.getSelectedItemIndex(),true);};
        close.onClick=[this]{if(auto* dialog=findParentComponentOfClass<juce::DialogWindow>())dialog->closeButtonPressed();};
        a.setVisible(type!=5);b.setVisible(type==3);amount.setVisible(type==2);keepRhythm.setVisible(type==1);keepHarmony.setVisible(type==1);hearA.setVisible(type==3||type==9);hearB.setVisible(type==3);circle.setVisible(type==5);report.setVisible(type!=5);apply.setVisible(type!=5);
        setSize(850,650);updateReport();
    }
    bool verifyCoachChoice(){if(!owner||kind!=3)return false;auto saved=owner->project;a.setSelectedItemIndex(0,juce::dontSendNotification);b.setSelectedItemIndex(1,juce::dontSendNotification);chosenVoice=1;chosenB=true;a.setSelectedItemIndex(2,juce::sendNotificationSync);const bool labelled=apply.getButtonText()==tr("APPLY A");commit();bool ok=labelled&&owner->project.settings.voicing==2;b.setSelectedItemIndex(3,juce::sendNotificationSync);const bool bLabel=apply.getButtonText()==tr("APPLY B");commit();ok=ok&&bLabel&&owner->project.settings.voicing==3;owner->project=std::move(saved);owner->changed(false);return ok;}
    ~MusicalTools()override{setLookAndFeel(nullptr);}
    void paint(juce::Graphics& g)override{g.fillAll(Palette::background);Branding::drawFullLogo(g,{20,12,300,55});g.setColour(Palette::accent);g.setFont(FamilyTheme::font(17,true));g.drawText(tr(title),340,26,480,30,juce::Justification::centredLeft);}
    void resized()override{a.setBounds(24,92,kind==3?350:802,32);b.setBounds(430,92,396,32);amount.setBounds(24,135,802,36);keepRhythm.setBounds(24,140,340,30);keepHarmony.setBounds(430,140,370,30);report.setBounds(24,186,802,360);circle.setBounds(160,88,530,490);hearA.setBounds(24,568,100,34);hearB.setBounds(136,568,100,34);apply.setBounds(560,568,120,34);close.setBounds(696,568,130,34);}
private:
    void updateCircle(){if(!owner)return;auto s=sectionPianoSettings(*owner);std::vector<CircleOfFifths::ChordMark> chords,diatonic;std::array<sgk::Chord,8> cs;std::array<sgk::VoicedChord,8> voiced;
        for(int i=0;i<s.progressionLength;++i){cs[(size_t)i]=sgk::GrooveEngine::chordForSlot(s,i);voiced[(size_t)i]=sgk::voiceChord(cs[(size_t)i],s.voicing,s.centre,nullptr);}
        auto scores=sgk::GrooveEngine::harmonyScores(s,cs,voiced);std::vector<float> transitions;
        for(int i=0;i<s.progressionLength;++i){const auto& chord=cs[(size_t)i];chords.push_back({chord.rootPc,chord.third==3,juce::String::fromUTF8(sgk::GrooveEngine::numeralForSlot(s,i).c_str()),scores.slot[(size_t)i]});transitions.push_back(scores.transition[(size_t)i]);}
        for(int i=0;i<7;++i){auto c=sgk::buildChord(s.keyRoot,s.scale,i,s.extension);diatonic.push_back({c.rootPc,c.third==3,juce::String::fromUTF8(sgk::romanNumeral(i,c).c_str()),1});}
        circle.setState(s.keyRoot,sgk::scaleIsMinor(s.scale),tr(sgk::scaleName(s.scale)),chords,transitions,-1,diatonic);
    }
    void updateReport(){if(!owner)return;if(kind==3)apply.setButtonText(tr(chosenB?"APPLY B":"APPLY A"));juce::String text=tr("Settings apply on the next generation; the MIDI already written stays editable.")+"\n\n";
        if(kind==3){for(auto* box:{&a,&b}){auto s=sectionPianoSettings(*owner);s.voicing=(sgk::Voicing)box->getSelectedItemIndex();auto v=sgk::GrooveEngine::voicingReport(s);text+=box==&a?"A: ":"B: ";text+=box->getText()+"\n"+tr("Range")+": "+juce::String(v.lowest)+" - "+juce::String(v.highest)+"\n"+tr("Average movement")+": "+juce::String(v.averageMove,2)+"\n"+tr("Biggest top leap")+": "+juce::String(v.biggestTopLeap)+"\n"+tr("Clashes")+": "+juce::String(v.clashes)+"\n\n";}}
        else if(kind==2){auto target=sgk::groovePatterns()[(size_t)a.getSelectedItemIndex()];auto mixed=sgk::morphPatterns(source,target,amount.getValue()/100.,seed);text+=juce::String::fromUTF8(mixed.rightHand.c_str())+"\n"+juce::String::fromUTF8(mixed.leftHand.c_str());}
        else if(kind==4&&!variants.empty()){auto s=resolveSectionHarmony(owner->project,owner->selectedSection);applyCodes(s,variants[(size_t)a.getSelectedItemIndex()].codes);for(auto& name:chordNames(s))text+=juce::String::fromUTF8(name.c_str())+"   ";}
        else if(kind==9){int to=-1;const auto answer=developTheme(owner->project,owner->trackForSession(themeSession),themeClip,themeNotes,a.getSelectedItemIndex(),to);
            if(to<0)text=tr("Select the theme's notes in a clip that has a following clip on this track: the answer goes there.");
            else if(answer.empty())text=tr("The next clip is too short for the theme: there is nothing to write.");
            else{text=tr("Theme")+": "+juce::String((int)themeNotes.size())+" "+tr("notes")+"  ->  "+tr("answer in the next clip, at the same place; it replaces the notes it covers (one Undo)")+"\n\n";for(const auto& n:answer)text+=juce::MidiMessage::getMidiNoteName(n.pitch,true,true,4)+" @ "+juce::String(n.start,2)+"   ";}}
        else text+=controlTip("DNA");report.setText(text,false);
    }
    static void applyCodes(Settings& s,const std::vector<int>& codes){sgk::ProgressionPreset preset{"Variation",s.scale,{},"",codes};auto slots=sgk::presetSlots(preset);s.manualChords.fill(false);s.chordCount=std::min(8,(int)slots.size());for(int i=0;i<s.chordCount;++i){s.degrees[(size_t)i]=slots[(size_t)i].degree;s.freeChords[(size_t)i]=slots[(size_t)i].freeCode;}}
    // The answer goes after the clip the theme was taken from, whatever is selected by now, and is heard at once.
    void writeAnswer(){auto& p=owner->project;const int track=owner->trackForSession(themeSession);int to=-1;const auto answer=developTheme(p,track,themeClip,themeNotes,a.getSelectedItemIndex(),to);
        if(to<0||answer.empty()){updateReport();return;}
        if(p.tracks[(size_t)track].locked||p.tracks[(size_t)track].clips[(size_t)to].locked){owner->message(tr("Unlock the track and clip first."),true);return;}
        owner->checkpoint();auto& target=p.tracks[(size_t)track].clips[(size_t)to];const auto before=target.notes;target.loopSource.clear();target.loopLength=target.loopPhase=0;const double first=answer.front().start,last=answer.back().start+answer.back().length;
        target.notes.erase(std::remove_if(target.notes.begin(),target.notes.end(),[&](const Note& n){return n.start>=first-1e-6&&n.start<last;}),target.notes.end());bendsFollowNotes(target,before);
        target.notes.insert(target.notes.end(),answer.begin(),answer.end());tidyNotes(target,p.clipLength(track,to));owner->changed(true,track);updateReport();}
    void commit(){if(!owner||owner->editingRestricted())return;if(kind==9){writeAnswer();return;}owner->checkpoint();auto& p=owner->project;auto& e=p.tracks[(size_t)owner->selectedTrack].engine;
        if(kind==1)applyPianoIntention(p,owner->selectedTrack,a.getSelectedItemIndex(),keepRhythm.getToggleState(),keepHarmony.getToggleState(),seed);
        if(kind==2){auto blend=sgk::morphPatterns(source,sgk::groovePatterns()[(size_t)a.getSelectedItemIndex()],amount.getValue()/100.,seed);for(int i=0;i<4;++i)if(e.segmentLocked[(size_t)i])sgk::copySegment(blend,source,i);e.segments={0,1,2,3};setPianoPattern(e,blend);}
        if(kind==3)p.settings.voicing=chosenVoice>=0?chosenVoice:a.getSelectedItemIndex();if(kind==4&&!variants.empty()){auto s=resolveSectionHarmony(p,owner->selectedSection);applyCodes(s,variants[(size_t)a.getSelectedItemIndex()].codes);storeHarmony(p,owner->selectedSection,s);}
        owner->changed(false);owner->showInstrument();updateReport();
    }
    void audition(int voicing,bool fromB=false){if(!owner||owner->editingRestricted()||owner->project.tracks[(size_t)owner->selectedTrack].locked||owner->clip().locked)return;owner->ensureTimelineClip();chosenVoice=voicing;chosenB=fromB;hearA.setToggleState(voicing==a.getSelectedItemIndex(),juce::dontSendNotification);hearB.setToggleState(voicing==b.getSelectedItemIndex(),juce::dontSendNotification);owner->checkpoint();owner->project.settings.voicing=voicing;generate(owner->project,Scope::clip,owner->selectedTrack,owner->clipIndex());owner->changed();owner->showInstrument();owner->audio.seek(owner->clipStart());owner->audio.play(true);updateReport();}
    std::vector<Note> themeNotes;std::uint64_t themeSession=0;int themeClip=-1;   // DEVELOP: where the theme was taken
    juce::Component::SafePointer<MainComponent> owner;int kind;int chosenVoice=-1;bool chosenB=false;sgk::GroovePattern source;std::uint32_t seed;DawLookAndFeel theme;juce::String title;juce::ComboBox a,b;juce::Slider amount;juce::ToggleButton keepRhythm,keepHarmony;juce::TextButton apply,hearA,hearB,close;juce::TextEditor report;CircleOfFifths circle;std::vector<sgk::GrooveEngine::ProgressionVariant> variants;
};
class LearnChords:public juce::Component,private juce::MidiInputCallback {
public:
    explicit LearnChords(MainComponent& m):owner(&m){setLookAndFeel(&theme);devices=juce::MidiInput::getAvailableDevices();for(size_t i=0;i<devices.size();++i)input.addItem(devices[i].name,(int)i+1);input.setTextWhenNothingSelected(tr("MIDI input"));input.setTooltip(tr("MIDI input"));input.onChange=[this]{disconnect();if(!owner||input.getSelectedId()==0)return;id=devices[(size_t)input.getSelectedItemIndex()].identifier;wasEnabled=owner->audio.devices.isMidiInputDeviceEnabled(id);owner->audio.devices.setMidiInputDeviceEnabled(id,true);owner->audio.devices.addMidiInputDeviceCallback(id,this);};addAndMakeVisible(input);addAndMakeVisible(status);status.setText(tr("Learn: play chords on your MIDI keyboard, they fill the progression slot by slot (press again to stop)"),juce::dontSendNotification);setSize(720,310);}
    bool verifyMidiLearning(){if(!owner)return false;auto original=owner->project;owner->project.settings.key=0;owner->project.settings.scale=0;for(int n:{60,64,67})receive(juce::MidiMessage::noteOn(1,n,1.f));for(int n:{60,64,67})receive(juce::MidiMessage::noteOff(1,n));bool ok=owner->project.settings.chordCount==1&&owner->project.settings.degrees[0]==0&&owner->project.settings.freeChords[0]==-1;for(int n:{57,60,64})receive(juce::MidiMessage::noteOn(1,n,1.f));for(int n:{57,60,64})receive(juce::MidiMessage::noteOff(1,n));ok=owner->project.settings.chordCount==2&&owner->project.settings.degrees[1]==5&&owner->project.settings.freeChords[1]==-1&&ok;for(int chord=0;chord<8;++chord){for(int n:{60,64,67})receive(juce::MidiMessage::noteOn(1,n,1.f));for(int n:{60,64,67})receive(juce::MidiMessage::noteOff(1,n));}ok=ok&&owner->project.settings.chordCount==8&&chordNames(owner->project.settings).size()==8;owner->project=std::move(original);owner->changed(false);owner->showInstrument();slot=learned=0;return ok;}
    void enablementChanged()override{if(!isEnabled()){down.fill(false);peak=mask=0;}}
    ~LearnChords()override{disconnect();setLookAndFeel(nullptr);}
    void resized()override{input.setBounds(24,95,getWidth()-48,34);status.setBounds(24,150,getWidth()-48,120);}
    void paint(juce::Graphics& g)override{g.fillAll(Palette::background);Branding::drawFullLogo(g,{20,14,300,55});g.setColour(Palette::accent);g.setFont(FamilyTheme::font(18,true));g.drawText(tr("LEARN"),360,24,300,34,juce::Justification::centredLeft);}
private:
    void disconnect(){if(owner&&id.isNotEmpty()){owner->audio.devices.removeMidiInputDeviceCallback(id,this);if(!wasEnabled)owner->audio.devices.setMidiInputDeviceEnabled(id,false);}id.clear();down.fill(false);peak=mask=0;}
    void handleIncomingMidiMessage(juce::MidiInput*,const juce::MidiMessage& message)override{juce::Component::SafePointer<LearnChords> safe(this);juce::MessageManager::callAsync([safe,message]{if(safe)safe->receive(message);});}
    void receive(const juce::MidiMessage& message){if(!owner)return;if(owner->editingRestricted()){down.fill(false);peak=mask=0;return;}if(message.isAllNotesOff()||message.isAllSoundOff()){down.fill(false);peak=mask=0;return;}if(!message.isNoteOnOrOff())return;down[(size_t)message.getNoteNumber()]=message.isNoteOn();int count=0,current=0,lowest=127;for(int i=0;i<128;++i)if(down[(size_t)i]){++count;current|=1<<(i%12);lowest=std::min(lowest,i);}if(count>peak){peak=count;mask=current;bass=lowest%12;}if(count==0){if(peak>=3)learn(mask,bass);peak=mask=0;}}
    void learn(int chordMask,int low){auto has=[chordMask](int pc){return (chordMask&(1<<((pc+24)%12)))!=0;};int best=-1,root=0;bool minor=false;for(int pc=0;pc<12;++pc){if(!has(pc))continue;int score=(has(pc+4)||has(pc+3)?4:0)+(has(pc+7)?3:has(pc+6)||has(pc+8)?1:0)+(has(pc+10)||has(pc+11)?2:0)+(pc==low?2:0);if(score>best){best=score;root=pc;minor=has(pc+3)&&!has(pc+4);}}if(best<5)return;owner->checkpoint();auto s=resolveSectionHarmony(owner->project,owner->selectedSection);int degree=-1;for(int i=0;i<7;++i){auto c=sgk::buildChord(s.key,s.scale,i,(sgk::Extension)s.extension);if(c.rootPc==root&&(c.third==3)==minor){degree=i;break;}}s.freeChords[(size_t)slot]=degree>=0?-1:sgk::freeChordCode(root-s.key,minor);s.manualChords[(size_t)slot]=degree<0;if(degree>=0)s.degrees[(size_t)slot]=degree;s.chordCount=learned==0?1:std::max(std::min(8,learned+1),s.chordCount);learned=std::min(8,learned+1);storeHarmony(owner->project,owner->selectedSection,s);status.setText(tr("Chord")+" "+juce::String(slot+1)+": "+juce::String::fromUTF8(chordNames(s)[(size_t)slot].c_str()),juce::dontSendNotification);slot=(slot+1)%8;owner->changed(false);owner->showInstrument();}
    juce::Component::SafePointer<MainComponent> owner;DawLookAndFeel theme;juce::ComboBox input;juce::Label status;juce::Array<juce::MidiDeviceInfo> devices;juce::String id;bool wasEnabled=false;std::array<bool,128> down{};int peak=0,mask=0,bass=0,slot=0,learned=0;
};
}
bool verifyPianoTools(MainComponent& owner,const juce::File& folder){
#if !FGA_SELF_TESTS
return false;
#else
    const auto original=owner.project;auto undos=owner.undoStack,redos=owner.redoStack;const bool wasDirty=owner.dirty;
    bool ok=true;const char* names[]{"piano-dna","piano-morph","piano-coach","piano-variants","piano-circle"};
    for(int kind=1;kind<=5;++kind){MusicalTools page(owner,kind);if(kind==3)ok=page.verifyCoachChoice()&&ok;auto image=page.createComponentSnapshot(page.getLocalBounds());if(auto out=folder.getChildFile(juce::String(names[kind-1])+".png").createOutputStream()){juce::PNGImageFormat png;ok=png.writeImageToStream(image,*out)&&ok;}else ok=false;}
    LearnChords learn(owner);ok=learn.verifyMidiLearning()&&ok;auto image=learn.createComponentSnapshot(learn.getLocalBounds());if(auto out=folder.getChildFile("piano-learn.png").createOutputStream()){juce::PNGImageFormat png;ok=png.writeImageToStream(image,*out)&&ok;}else ok=false;
    // C6: drive the actual IMPORT MIDI chooser callback and its Undo boundary.
    const int originalTrack=owner.selectedTrack;auto fileChoice=std::move(owner.fileChoiceForTest);
    owner.project=newProject(0);owner.project.sections={{Section::main,2,"Import"},{Section::main,2,"Locked"}};owner.project.normalise();owner.project.settings.key=0;owner.project.settings.scale=1;generate(owner.project);
    owner.project.tracks[1].locked=true;owner.project.tracks[0].clips[1].locked=true;owner.selectedTrack=0;owner.undoStack.clear();owner.redoStack.clear();owner.changed();
    const auto before=owner.project;auto source=newProject(0);source.settings.key=6;source.settings.scale=0;source.settings.chordCount=4;source.settings.degrees={0,3,4,0,0,0,0,0};source.settings.freeChords.fill(-1);source.settings.manualChords.fill(false);generate(source);
    const auto bytes=midiFile(source,0);const auto imported=folder.getChildFile("harmony-import.mid");imported.replaceWithData(bytes.data(),bytes.size());
    owner.fileChoiceForTest=[imported](const juce::File&,int,std::function<void(juce::File)> selected,std::function<void()>){selected(imported);};
    owner.showPianoTools(6);
    bool importedOk=owner.project.settings.key!=before.settings.key&&owner.project.tracks[0].clips[0].notes!=before.tracks[0].clips[0].notes&&owner.project.tracks[1].clips==before.tracks[1].clips&&owner.project.tracks[0].clips[1]==before.tracks[0].clips[1]&&owner.undoStack.size()==1;
    const auto after=owner.project;owner.undo(false);importedOk=importedOk&&owner.project.settings.key==before.settings.key&&owner.project.tracks[0].clips==before.tracks[0].clips;owner.undo(true);importedOk=importedOk&&owner.project.settings.key==after.settings.key&&owner.project.tracks[0].clips==after.tracks[0].clips;
    folder.getChildFile("harmony-import.txt").replaceWithText(importedOk?"PASS musical IMPORT MIDI updates harmonic playback, preserves locks and uses one Undo/Redo step":"FAIL musical IMPORT MIDI playback or Undo/locks");ok=importedOk&&ok;
    // DEVELOP: the answer goes after the theme's own clip whatever is selected by now, it plays at once, one Undo removes it; a locked clip is left alone and says so.
    {owner.project=newProject(0);owner.project.sections={{Section::main,2,"Theme"},{Section::main,2,"Answer"}};owner.project.normalise();for(auto& t:owner.project.tracks)for(auto& c:t.clips)c.notes.clear();owner.project.tracks[0].clips[0].notes={{0,.5,60,100,0},{1,.5,64,100,0},{2,1,67,100,0}};
     owner.undoStack.clear();owner.redoStack.clear();owner.select(0,0);owner.changed();const auto theme=owner.project;MusicalTools develop(owner,9);owner.select(1,0);
     const auto played=[&]{const auto sent=owner.audio.noteOnsSent(0);owner.audio.devices.closeAudioDevice();juce::AudioBuffer<float> block(2,512);juce::AudioIODeviceCallbackContext context;owner.audio.seek(owner.project.sectionStart(1));owner.audio.play(true);for(int n=0;n<200;++n)owner.audio.audioDeviceIOCallbackWithContext(nullptr,0,block.getArrayOfWritePointers(),2,512,context);owner.audio.stop();return (int)(owner.audio.noteOnsSent(0)-sent);};
     develop.commitForTest();const auto& answer=owner.project.tracks[0].clips[1].notes;bool developed=answer.size()==3&&owner.project.tracks[1].clips==theme.tracks[1].clips&&owner.undoStack.size()==1&&played()==3;
     owner.undo(false);developed=developed&&owner.project.tracks[0].clips==theme.tracks[0].clips&&played()==0;owner.project.tracks[0].clips[1].locked=true;owner.undoStack.clear();develop.commitForTest();developed=developed&&owner.project.tracks[0].clips[1].notes.empty()&&owner.undoStack.empty();
     folder.getChildFile("develop.txt").replaceWithText(developed?"PASS DEVELOP writes the answer after the theme's clip, plays it at once, one Undo; a locked clip stays":"FAIL DEVELOP answer, playback, Undo or lock");ok=developed&&ok;}
    owner.fileChoiceForTest=std::move(fileChoice);owner.selectedTrack=originalTrack;
    owner.project=original;owner.undoStack=std::move(undos);owner.redoStack=std::move(redos);owner.changed();owner.dirty=wasDirty;
    folder.getChildFile("piano-tools.txt").replaceWithText(ok?"PASS original DNA/Morph/Voicing Coach/Chord Variants/Circle rendered; MIDI Learn retains eight slots after ten chords; Coach APPLY follows the selected voicing":"FAIL piano musical tools or MIDI Learn");
    return ok;
#endif
}
void MainComponent::randomPianoMaterial(bool velocities,bool bass){checkpoint();auto& e=project.tracks[(size_t)selectedTrack].engine;auto source=playingPattern(*this);const auto seed=(std::uint32_t)juce::Random::getSystemRandom().nextInt({1,100000});auto target=sgk::makeRandomPattern(seed,(float)(e.density<0?project.settings.density:e.density),project.settings.genre);if(!velocities){for(int i=0;i<4;++i)if(e.segmentLocked[(size_t)i])sgk::copySegment(target,source,i);if(bass)target.rightHand=source.rightHand;else target.leftHand=source.leftHand;sgk::repairHolds(target.rightHand);sgk::repairHolds(target.leftHand);e.segments={0,1,2,3};setPianoPattern(e,target);}else {if(e.pattern!=sgk::userPatternIndex())setPianoPattern(e,source);auto& row=selectedTrack==1?e.userVelLeft:e.userVelRight;for(size_t i=0;i<32;++i)if(!e.segmentLocked[i/8])row[i]=(unsigned char)juce::Random::getSystemRandom().nextInt({45,128});}applyInstrumentSettings(selectedTrack,false);}
void MainComponent::showPianoTools(int type){
    if(musicalToolWindow){const bool toggleLearn=type==8&&musicalToolKind==8;musicalToolWindow->closeButtonPressed();musicalToolWindow=nullptr;if(toggleLearn)return;}
    musicalToolKind=type;
    if(type==6){chooseFile(tr("Import a MIDI file..."),"*.mid;*.midi",juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,[this](juce::File file){juce::FileInputStream input(file);juce::MidiFile midi;if(!midi.readFrom(input)||midi.getTimeFormat()<=0){message(tr("Could not read MIDI"),true);return;}std::vector<sgk::AnalyzedNote> notes;for(int track=0;track<midi.getNumTracks();++track){auto sequence=*midi.getTrack(track);sequence.updateMatchedPairs();for(int i=0;i<sequence.getNumEvents();++i){auto* event=sequence.getEventPointer(i);if(event->message.isNoteOn()&&event->noteOffObject)notes.push_back({event->message.getTimeStamp()/midi.getTimeFormat(),event->noteOffObject->message.getTimeStamp()/midi.getTimeFormat(),event->message.getNoteNumber(),event->message.getVelocity()});}}auto analysis=sgk::analyzeHarmony(notes);if(!analysis.ok){message(tr("Could not read MIDI"),true);return;}flushGlobalFeel();instrumentPanel.flushRender();checkpoint();project.settings.key=analysis.keyRoot;project.settings.scale=analysis.scale;project.settings.chordSteps=8<<analysis.chordLengthChoice;project.settings.chordCount=std::min(8,(int)analysis.slots.size());for(int i=0;i<project.settings.chordCount;++i){project.settings.degrees[(size_t)i]=analysis.slots[(size_t)i].degree;project.settings.freeChords[(size_t)i]=analysis.slots[(size_t)i].freeCode;project.settings.manualChords[(size_t)i]=false;}if(analysis.groove.length()>0&&!project.tracks[(size_t)selectedTrack].locked)setPianoPattern(project.tracks[(size_t)selectedTrack].engine,analysis.groove);applyInstrumentSettings(0,true);showInstrument();});return;}
    if(type==7){juce::PopupMenu menu;menu.addItem(1,tr("Save preset as..."));menu.addItem(2,tr("Load preset..."));juce::Component::SafePointer<MainComponent> safe(this);menu.showMenuAsync(juce::PopupMenu::Options(),[safe](int id){if(!safe||id==0)return;safe->chooseFile(id==1?tr("Save preset as..."):tr("Load preset..."),"*.fgapreset",(id==1?juce::FileBrowserComponent::saveMode:juce::FileBrowserComponent::openMode)|juce::FileBrowserComponent::canSelectFiles,[safe,id](juce::File file){if(!safe)return;if(id==1){auto preset=newProject(safe->project.settings.genre);preset.settings=safe->project.settings;for(auto& t:preset.tracks)for(auto& c:t.clips)c.notes.clear();preset.tracks[(size_t)safe->selectedTrack].engine=safe->project.tracks[(size_t)safe->selectedTrack].engine;preset.tracks[(size_t)safe->selectedTrack].sound=safe->project.tracks[(size_t)safe->selectedTrack].sound;auto result=saveProject(preset,file.withFileExtension("fgapreset"));if(result.failed())safe->message(result.getErrorMessage(),true);}else{Project preset;auto result=loadProject(file,preset);if(result.failed()){safe->message(result.getErrorMessage(),true);return;}safe->checkpoint();safe->project.tracks[(size_t)safe->selectedTrack].engine=preset.tracks[(size_t)safe->selectedTrack].engine;safe->project.tracks[(size_t)safe->selectedTrack].sound=preset.tracks[(size_t)safe->selectedTrack].sound;if(safe->selectedTrack==0){safe->project.settings.voicing=preset.settings.voicing;safe->project.settings.extension=preset.settings.extension;}if(safe->selectedTrack==1)safe->project.settings.bassMode=preset.settings.bassMode;if(safe->selectedTrack==2)safe->project.settings.stringsMode=preset.settings.stringsMode;safe->changed(false);safe->showInstrument();}});});return;}
    juce::DialogWindow::LaunchOptions options;options.dialogTitle="Fase Groove Piano / "+tr(type==8?"LEARN":"Musical tools");options.dialogBackgroundColour=Palette::background;options.useNativeTitleBar=true;options.resizable=false;if(type==8)options.content.setOwned(new LearnChords(*this));else options.content.setOwned(new MusicalTools(*this,type));musicalToolWindow=options.launchAsync();
}
}
