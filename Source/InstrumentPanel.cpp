// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "InstrumentPanel.h"
#include "MainComponent.h"
#include "UiText.h"
#include "Branding.h"
#include "FamilyControls.h"
#include "PianoStepGrid.h"
#include "../ThirdParty/fasegrooveguitar/Source/engine/Generators.h"
#include "../ThirdParty/fasegroovelead/Source/engine/Generators.h"
#include "../ThirdParty/fasegroovedrums/Source/engine/Generators.h"
#include "../ThirdParty/fasegroovepiano/Source/engine/GrooveEngine.h"
namespace fga {
namespace {
bool usesPianoGrid(const Project& p,int track) {
    if(track==0)return true;
    if(track==1)return p.settings.bassMode!=0&&!sgk::isBassLine((sgk::BassMode)p.settings.bassMode);
    return track==2&&(p.settings.stringsMode==(int)sgk::StringsMode::stabs||p.settings.stringsMode==(int)sgk::StringsMode::answerStabs);
}
}
class ChordSummary:public juce::Component,public juce::SettableTooltipClient {
public:
    MainComponent& owner;std::function<void()> edit;
    juce::TextButton progression { tr("PROGRESSION...") };
    IconButton dice { IconButton::Icon::dice };
    ChordSummary(MainComponent& o,std::function<void()> fn,std::function<void()> randomise):owner(o),edit(std::move(fn)){
        setTooltip(controlTip("PROGRESSION"));
        progression.onClick=edit;progression.setTooltip(controlTip("PROGRESSION"));addAndMakeVisible(progression);
        dice.iconColour=Palette::accent;dice.onClick=std::move(randomise);dice.setTooltip(controlTip("RANDOM CHORDS"));addAndMakeVisible(dice);
    }
    void resized()override{
        // Guitar::ChordPanel: progression followed by its 36px dice button.
        // The key selector remains in the shared DAW header.
        progression.setBounds(0,0,getWidth()-40,26);dice.setBounds(getWidth()-36,0,36,26);
    }
    void mouseDown(const juce::MouseEvent&)override{edit();}
    void paint(juce::Graphics& g)override{
        const auto& names=owner.cachedChordNames();const auto harmony=activeHarmony(owner.project,owner.selectedSection);
        const int rows=names.size()>4?2:1,perRow=((int)names.size()+rows-1)/rows;const float w=getWidth()/(float)perRow,h=76.f/rows;
        for(size_t i=0;i<names.size();++i){
            const bool small=rows>1;
            auto r=juce::Rectangle<float>((i%perRow)*w,34+(i/perRow)*h,w,h).reduced(3,small?1.5f:0.f);
            g.setColour(Palette::control);g.fillRoundedRectangle(r,6);
            g.setColour(Palette::panelEdge.brighter(.15f));g.drawRoundedRectangle(r.reduced(.5f),6,1);
            auto inner=r.reduced(4,small?2.f:6.f);
            g.setColour(Palette::dim);g.setFont(FamilyTheme::font(small?8.f:9.5f,true));
            const juce::String slotPos=harmony.chordSteps==8?juce::String((int)(i/2)+1)+(i%2?".3":""):juce::String(1+(int)i*std::max(1,harmony.chordSteps/16));
            g.drawText(small?slotPos:tr("Bar").toUpperCase()+" "+slotPos,
                       inner.removeFromTop(small?9.f:12.f),juce::Justification::centred);
            const auto name=juce::String::fromUTF8(names[i].c_str());
            g.setColour(Palette::text);g.setFont(FamilyTheme::font(small?12.5f:name.length()>5?15.f:19.f,true));
            g.drawFittedText(name,inner.toNearestInt(),juce::Justification::centred,1,.6f);
        }
        g.setColour(Palette::dim);g.setFont(FamilyTheme::font(10));g.drawText(tr("The chord slots play"),0,getHeight()-28,getWidth(),26,juce::Justification::centred);
    }
};
// DrumPads geometry and rendering from Drums::PluginEditor. In the multitrack
// arranger a pad selects that drum's settings; right-click toggles track mute.
class DrumPads : public juce::Component,public juce::SettableTooltipClient {
public:
    MainComponent& owner;
    explicit DrumPads(MainComponent& o):owner(o){setTooltip(tr("Click a pad to select its drum track. Right-click: mute."));}
    juce::Rectangle<float> padBounds(int lane)const{
        const float w=getWidth()/4.f,h=getHeight()/4.f;
        auto r=juce::Rectangle<float>(w*(lane%4),h*(lane/4),w,h).reduced(4);
        if(lane==fgd::numLanes-1)r=juce::Rectangle<float>(0,h*3,getWidth(),h).reduced(4);
        return r;
    }
    void paint(juce::Graphics& g)override{
        for(int lane=0;lane<fgd::numLanes;++lane){
            const auto r=padBounds(lane);const auto& track=owner.project.tracks[(size_t)lane+4];
            const auto ink=lane==0?Palette::accent:lane<4?Palette::accent2:lane<7||lane==12?Palette::cymbals:lane==11?Palette::toms:Palette::percussion;
            const float light=std::clamp(owner.audio.level(lane+4),0.f,1.f);const bool selected=owner.selectedTrack==lane+4;
            g.setColour(Palette::control.interpolatedWith(ink,track.mute?0.f:.12f+.75f*light));g.fillRoundedRectangle(r,6);
            g.setColour(selected?Palette::text:ink.withAlpha(track.mute?.2f:.55f));g.drawRoundedRectangle(r.reduced(.5f),6,selected?2.f:1.f);
            auto text=r.reduced(6,4);g.setColour(track.mute?Palette::dim:Palette::text);g.setFont(FamilyTheme::font(11,true));g.drawText(tr(fgd::laneShortName(lane)),text.removeFromTop(text.getHeight()*.6f),juce::Justification::bottomLeft);
            g.setFont(FamilyTheme::font(9.5f));g.setColour(Palette::dim);g.drawText(track.mute?tr("MUTE"):track.instrument=="sample"?tr("SAMPLE"):juce::String(track.engine.midiNote<0?fgd::defaultNote(lane):track.engine.midiNote),text,juce::Justification::topLeft);
        }
    }
    void mouseDown(const juce::MouseEvent& e)override{
        for(int lane=0;lane<fgd::numLanes;++lane)if(padBounds(lane).contains(e.position)){
            if(e.mods.isPopupMenu()){owner.checkpoint();auto& t=owner.project.tracks[(size_t)lane+4];t.mute=!t.mute;owner.changed(false);repaint();}
            else{juce::Component::SafePointer<MainComponent> safe(&owner);juce::MessageManager::callAsync([safe,lane]{if(safe){safe->select(lane+4,safe->selectedSection);safe->showInstrument();}});}
            return;
        }
    }
};
InstrumentPanel::InstrumentPanel(MainComponent& m):owner(m){
    addChildComponent(circle);
    circle.setFamilyFont(true);   // the arranger draws it with the family typeface
    circle.setFreeMode(Localisation::setting("freeCircle","1")!="0");
    circle.onPick=[this](int root,bool minor){owner.checkpoint();if(sectionHarmonyEnabled(owner.project,owner.selectedSection)){auto& h=owner.project.sections[(size_t)owner.selectedSection].harmony;const int scale=h.scale>=0?h.scale:owner.project.settings.scale;h.key=root;if(minor!=sgk::scaleIsMinor(scale))h.scale=minor?2:0;generate(owner.project,Scope::section,owner.selectedTrack,owner.selectedSection,0);owner.changed();}else{auto& s=owner.project.settings;const bool modeMinor=sgk::scaleIsMinor(s.scale);s.key=root;if(minor!=modeMinor)s.scale=minor?2:0;owner.applyInstrumentSettings(owner.selectedTrack,true);}updateCircle();};
    circle.onMoveChord=[this](int slot,int degree,int root,bool minor){const auto current=activeHarmony(owner.project,owner.selectedSection);if(slot<0||slot>=current.chordCount)return;owner.checkpoint();if(sectionHarmonyEnabled(owner.project,owner.selectedSection)){auto& h=owner.project.sections[(size_t)owner.selectedSection].harmony;if(degree>=0){h.degrees[(size_t)slot]=degree;h.freeChords[(size_t)slot]=-1;h.manualChords[(size_t)slot]=false;}else{h.freeChords[(size_t)slot]=sgk::freeChordCode(root-(h.key>=0?h.key:owner.project.settings.key),minor);h.manualChords[(size_t)slot]=true;}generate(owner.project,Scope::section,owner.selectedTrack,owner.selectedSection,0);owner.changed();}else{auto& s=owner.project.settings;if(degree>=0){s.degrees[(size_t)slot]=degree;s.freeChords[(size_t)slot]=-1;s.manualChords[(size_t)slot]=false;}else{s.freeChords[(size_t)slot]=sgk::freeChordCode(root-s.key,minor);s.manualChords[(size_t)slot]=true;}owner.applyInstrumentSettings(owner.selectedTrack,true);}updateCircle();};
}
void InstrumentPanel::updateCircle(){
    Clip context;context.position=owner.project.sectionStart(owner.selectedSection);
    auto s=pianoEngineSettings(owner.project,owner.selectedTrack,owner.clip().seed,owner.clip().motifSeed,&context);
    std::vector<CircleOfFifths::ChordMark> chords,diatonic;
    std::array<sgk::Chord,8> cs;std::array<sgk::VoicedChord,8> voiced;
    for(int i=0;i<s.progressionLength;++i){cs[(size_t)i]=sgk::GrooveEngine::chordForSlot(s,i);voiced[(size_t)i]=sgk::voiceChord(cs[(size_t)i],s.voicing,s.centre,nullptr);}
    auto scores=sgk::GrooveEngine::harmonyScores(s,cs,voiced);std::vector<float> transitions;
    for(int i=0;i<s.progressionLength;++i){const auto& c=cs[(size_t)i];chords.push_back({c.rootPc,c.third==3,juce::String::fromUTF8(sgk::GrooveEngine::numeralForSlot(s,i).c_str()),scores.slot[(size_t)i]});transitions.push_back(scores.transition[(size_t)i]);}
    for(int i=0;i<7;++i){auto c=sgk::buildChord(s.keyRoot,s.scale,i,s.extension);diatonic.push_back({c.rootPc,c.third==3,juce::String::fromUTF8(sgk::romanNumeral(i,c).c_str()),1});}
    circle.setState(s.keyRoot,s.scale==2,tr(sgk::scaleName(s.scale)),chords,transitions,-1,diatonic);
}
void InstrumentPanel::refreshFromProject(){
    const auto& t=owner.project.tracks[(size_t)owner.selectedTrack];const auto& s=owner.project.settings;const auto harmony=activeHarmony(owner.project,owner.selectedSection);
    if((builtTrack!=owner.selectedTrack||builtGrid!=usesPianoGrid(owner.project,owner.selectedTrack)||builtInternal!=(t.instrument=="internal"))&&!rebuildPending) {
        rebuildAsync();
    }
    for(auto& c:controls){const auto name=c.component->getProperties()["fgaControl"].toString();if(auto* slider=dynamic_cast<juce::Slider*>(c.component.get())){if(name=="Riff seed")slider->setValue(t.engine.riffSeed,juce::dontSendNotification);if(name=="Part volume")slider->setValue(t.engine.laneVolume[(size_t)guitarLane]*100,juce::dontSendNotification);for(int lane=0;lane<12&&(owner.selectedTrack==3||owner.selectedTrack==leadTrack);++lane)if(name==juce::String((owner.selectedTrack==leadTrack?fgl::laneShortName(lane):fgg::laneShortName(lane)))+" VOLUME")slider->setValue(t.engine.laneVolume[(size_t)lane]*100,juce::dontSendNotification);}
        if(auto* b=dynamic_cast<juce::Button*>(c.component.get())){if(name=="SOLISTA")b->setToggleState(s.guitarLead,juce::dontSendNotification);}
        if(auto* box=dynamic_cast<juce::ComboBox*>(c.component.get())){if(name=="Sound"){box->setSelectedItemIndex(t.sound,juce::dontSendNotification);box->setEnabled(t.instrument=="internal");}if(name=="GROOVE")box->setSelectedItemIndex(t.engine.pattern+1,juce::dontSendNotification);if(name=="BASS LINE")box->setSelectedItemIndex(s.bassMode,juce::dontSendNotification);if(name=="Voicing")box->setSelectedItemIndex(s.voicing,juce::dontSendNotification);if(name=="Extensions")box->setSelectedItemIndex(s.extension,juce::dontSendNotification);if(name=="Length")box->setSelectedItemIndex(harmony.chordCount-1,juce::dontSendNotification);if(name=="Each chord")box->setSelectedItemIndex(harmony.chordSteps==8?0:harmony.chordSteps==16?1:harmony.chordSteps==32?2:3,juce::dontSendNotification);if(name.startsWith("Degree "))box->setSelectedItemIndex(harmony.degrees[(size_t)std::clamp(name.fromLastOccurrenceOf(" ",false,false).getIntValue()-1,0,7)],juce::dontSendNotification);}
    }
    repaintMeters();if(owner.selectedTrack<3)updateCircle();repaint();
}
namespace {
// Audio-only controls change the mix, not the notes.
bool mixOnly(const juce::String& n){return n=="Part volume"||n.endsWith(" VOLUME")||n=="TONE"||n=="REVERB"||n=="CHORUS"||n=="PUMP"||n=="PUMP RELEASE";}
// Shared chord settings: piano, bass, strings and guitar all follow them.
bool harmonyControl(const juce::String& n){return n=="Voicing"||n=="Extensions"||n=="Ready progressions"||n=="Length"||n=="Each chord"||n.startsWith("Degree ");}
}
void InstrumentPanel::rebuildAsync(){if(rebuildPending)return;rebuildPending=true;juce::Component::SafePointer<InstrumentPanel> self(this);juce::MessageManager::callAsync([self]{if(self&&self->rebuildPending)self->rebuild();});}
void InstrumentPanel::scheduleRender(){renderTrack=owner.selectedTrack;if(!renderTimer.isTimerRunning())renderTimer.startTimer(50);}
void InstrumentPanel::flushRender(){renderTimer.stopTimer();const int track=std::exchange(renderTrack,-1);if(track>=0)owner.applyInstrumentSettings(track,false);}
void InstrumentPanel::repaintMeters(bool meters){
    if(builtTrack!=owner.selectedTrack)return;
    const auto& track=owner.project.tracks[(size_t)builtTrack];
    for(auto& c:controls){if(meters&&dynamic_cast<DrumPads*>(c.component.get()))c.component->repaint();
        if(auto* slider=dynamic_cast<juce::Slider*>(c.component.get())){const auto name=c.component->getProperties()["fgaControl"].toString();
            if(name=="TONE")owner.updateParameterDisplay(*slider,track.engine.tone*100,0,track);
            else if(name=="REVERB")owner.updateParameterDisplay(*slider,track.engine.reverb*100,1,track);
            else if(name=="CHORUS")owner.updateParameterDisplay(*slider,track.engine.chorus*100,2,track);
            else if(name=="PUMP")owner.updateParameterDisplay(*slider,track.engine.pump*100,3,track);
        }
    }
}
void InstrumentPanel::heading(const juce::String& name){headings.push_back({name,(int)controls.size()});}
// Panel edits re-render the part at once, as in the plugins; locks hold.
void InstrumentPanel::apply(std::function<void(EngineOptions&)> fn){owner.checkpoint();fn(owner.project.tracks[(size_t)owner.selectedTrack].engine);owner.applyInstrumentSettings(owner.selectedTrack,false);owner.message("Changes re-render this part right away; locked tracks and clips are kept.");}
void InstrumentPanel::knob(const juce::String& name,double lo,double hi,double step,double value,std::function<void(EngineOptions&,double)> fn,const juce::String& suffix){
    auto c=std::make_unique<juce::Slider>();c->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);c->setTextBoxStyle(juce::Slider::TextBoxBelow,false,70,owner.selectedTrack<3?16:15);c->setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);c->setRange(lo,hi,step);c->setValue(value,juce::dontSendNotification);c->setTextValueSuffix(suffix);c->getProperties().set("fgaControl",name);c->setTooltip(controlTip(name));auto* raw=c.get();owner.trackGesture(*c,[this]{flushRender();});
    // Turning a knob only updates the settings; the part re-renders at most every 50 ms and once more when the drag ends.
    c->onValueChange=[this,raw,fn,name]{if(!MainComponent::inGesture(*raw))owner.checkpoint(raw);fn(owner.project.tracks[(size_t)owner.selectedTrack].engine,owner.valueFromControl(*raw));
        if(!mixOnly(name)){scheduleRender();return;}
        owner.dirty=true;owner.audio.updateMix(owner.project);if(name=="Part volume"||name.endsWith(" VOLUME"))refreshFromProject();};addAndMakeVisible(*c);controls.push_back({std::move(c),name,true});
}
void InstrumentPanel::choice(const juce::String& name,const juce::StringArray& items,int selected,std::function<void(EngineOptions&,int)> fn){auto c=std::make_unique<juce::ComboBox>();c->addItemList(items,1);c->setSelectedItemIndex(selected,juce::dontSendNotification);auto* raw=c.get();c->getProperties().set("fgaControl",name);c->setTooltip(controlTip(name));c->onChange=[this,raw,fn]{apply([&](EngineOptions& e){fn(e,raw->getSelectedItemIndex());});};addAndMakeVisible(*c);controls.push_back({std::move(c),name,false});}
void InstrumentPanel::sharedChoice(const juce::String& name,const juce::StringArray& items,int selected,std::function<void(int)> fn){auto c=std::make_unique<juce::ComboBox>();c->addItemList(items,1);c->setSelectedItemIndex(selected,juce::dontSendNotification);if(selected<0)c->setTextWhenNothingSelected("Browse...");c->getProperties().set("fgaControl",name);auto* raw=c.get();c->onChange=[this,raw,fn,name]{owner.checkpoint();fn(raw->getSelectedItemIndex());if(harmonyControl(name))owner.applyInstrumentSettings(owner.selectedTrack,true);else owner.changed(false);};addAndMakeVisible(*c);controls.push_back({std::move(c),name,false});}
void InstrumentPanel::action(const juce::String& name,std::function<void()> fn){std::unique_ptr<juce::Button> c;if(name=="RND LANE"||name=="<"||name==">"){auto icon=std::make_unique<IconButton>(name=="<"?IconButton::Icon::left:name==">"?IconButton::Icon::right:IconButton::Icon::dice);if(name=="RND LANE")icon->iconColour=Palette::accent;c=std::move(icon);}else c=std::make_unique<juce::TextButton>(tr(name=="RANDOM CHORDS"?"Random":name));c->getProperties().set("fgaControl",name);c->setTooltip(controlTip(name));c->onClick=std::move(fn);addAndMakeVisible(*c);controls.push_back({std::move(c),{},false});}
void InstrumentPanel::toggle(const juce::String& name,bool value,std::function<void(EngineOptions&,bool)> fn){
    std::unique_ptr<juce::Button> c;
    const bool compact=name=="Part mute"||name=="Crash after fill"||name=="Strum after fill"||name=="Resolve after fill";
    const auto text=tr(name=="Part mute"?"MUTE":name=="Crash after fill"?"CRASH":name=="Strum after fill"?"BIG STRUM":name=="Resolve after fill"?"RESOLVE":name);
    if(compact)c=std::make_unique<juce::TextButton>(text);else c=std::make_unique<juce::ToggleButton>(text);
    c->setClickingTogglesState(true);c->setToggleState(value,juce::dontSendNotification);auto* raw=c.get();c->getProperties().set("fgaControl",name);c->setTooltip(controlTip(name));c->onClick=[this,raw,fn]{apply([&](EngineOptions& e){fn(e,raw->getToggleState());});};addAndMakeVisible(*c);controls.push_back({std::move(c),{},false});
}

void InstrumentPanel::rebuild(){
    rebuildPending=false;flushRender();builtTrack=owner.selectedTrack;builtGrid=usesPianoGrid(owner.project,owner.selectedTrack);builtInternal=owner.project.tracks[(size_t)owner.selectedTrack].instrument=="internal";
    controls.clear();headings.clear();const int track=owner.selectedTrack;const auto e=owner.project.tracks[(size_t)track].engine;const bool piano=track==0,bass=track==1,strings=track==2,lead=track==leadTrack,guitar=track==3||lead,drum=isDrumTrack(track);
    if(isManualTrack(track)){
        const auto& mt=owner.project.tracks[(size_t)track];
        circle.setVisible(false);if(builtInternal||(!mt.vocalChops&&mt.part==0))heading("GUIDE SOUND");
        if(builtInternal){juce::StringArray sounds;for(int i=0;i<builtInSoundCount(track);++i)sounds.add(builtInSoundName(track,i));sharedChoice("Sound",sounds,mt.sound,[this](int v){owner.project.tracks[(size_t)owner.selectedTrack].sound=v;});knob("TONE",0,100,1,e.tone*100,[](auto& o,double v){o.tone=v/100;}," %");knob("REVERB",0,100,1,e.reverb*100,[](auto& o,double v){o.reverb=v/100;}," %");
            if(mt.part==1){knob("PUMP",0,100,1,e.pump*100,[](auto& o,double v){o.pump=v/100;}," %");knob("PUMP RELEASE",5,100,1,e.pumpRelease*100,[](auto& o,double v){o.pumpRelease=v/100;}," % beat");sharedChoice("Sidechain Source",{"Tempo (internal)","Kick MIDI"},e.pumpSource,[this](int v){owner.project.tracks[(size_t)owner.selectedTrack].engine.pumpSource=v;});sharedChoice("Sidechain Rate",{"1/4","1/8","1/2","1/16"},e.pumpRate,[this](int v){owner.project.tracks[(size_t)owner.selectedTrack].engine.pumpRate=v;});}
            if(mt.part==2)knob("CHORUS",0,100,1,e.chorus*100,[](auto& o,double v){o.chorus=v/100;}," %");
        }
        if(mt.vocalChops){
            heading("VOCAL CHOPS");knob("DENSITY",0,100,1,e.density*100,[](auto& o,double v){o.density=v/100;}," %");knob("GATE",12.5,150,1,e.gate*100,[](auto& o,double v){o.gate=v/100;}," %");knob("HUMANIZE",0,100,1,std::max(0.,e.humanize)*100,[](auto& o,double v){o.humanize=v/100;}," %");
            action("LOAD SAMPLE",[this]{owner.browseSamplesFor(owner.selectedTrack);});action("STUDIO",[this]{if(owner.audio.sampleAsset(owner.selectedTrack))owner.showStudio();else owner.browseSamplesFor(owner.selectedTrack);});action("RND LANE",[this]{owner.regenerate(Scope::clip);});
            for(auto& c:controls){const auto name=c.component->getProperties()["fgaControl"].toString();juce::String tip;
                if(name=="DENSITY")tip="Number of short vocal triggers per phrase; zero leaves silence.";
                if(name=="GATE")tip="MIDI note duration. Edit slice audio length in Studio.";
                if(name=="RND LANE")tip="Write another sparse vocal phrase.";
                if(name=="LOAD SAMPLE")tip="Choose a voice sample and prepare its slices.";
                if(name=="STUDIO")tip="Edit vocal slices, tuning and envelopes in Studio.";
                if(tip.isNotEmpty()){c.component->getProperties().set("fgaTip",tip);if(auto* client=dynamic_cast<juce::SettableTooltipClient*>(c.component.get()))client->setTooltip(tr(tip));}
            }
        }else if(mt.part==1){
            heading("SUB BASS");action("RND LANE",[this]{owner.regenerate(Scope::clip);});
        }else if(mt.part==2){
            heading("COUNTER MELODY");knob("DENSITY",0,100,1,(e.density<0?owner.project.settings.density:e.density)*100,[](auto& o,double v){o.density=v/100;}," %");action("RND LANE",[this]{owner.regenerate(Scope::clip);});
        }
        action("EDIT MIDI",[this]{owner.showEditor();});translateControls(*this);resized();refreshFromProject();return;
    }
    if(lead)choice("Global octave",{"-2","-1","0","+1","+2"},e.globalOctave+2,[](auto& o,int v){o.globalOctave=v-2;});
    if(piano){heading("HARMONY & SCALES");juce::StringArray voicings,extensions;for(int i=0;i<sgk::numVoicings;++i)voicings.add(sgk::voicingName(i));for(int i=0;i<sgk::numExtensions;++i)extensions.add(sgk::extensionName(i));sharedChoice("Voicing",voicings,owner.project.settings.voicing,[this](int v){owner.project.settings.voicing=v;});sharedChoice("Extensions",extensions,owner.project.settings.extension,[this](int v){owner.project.settings.extension=v;});}
    heading(piano?"PIANO / GROOVE":bass?"BASS / GROOVE":strings?"STRINGS / GROOVE":guitar?(lead?"LEAD / GROOVE":"GUITAR / GROOVE"):"DRUMS / "+juce::String::fromUTF8(owner.project.tracks[(size_t)track].name.c_str()).toUpperCase());
    juce::StringArray patterns{"Genre / automatic"};if(track<3)for(const auto& p:sgk::groovePatterns())patterns.add(juce::String::fromUTF8((p.category+" / "+p.name).c_str()));else if(lead)for(const auto& p:fgl::leadPatterns())patterns.add(juce::String::fromUTF8(p.name.c_str()));else if(guitar)for(const auto& p:fgg::guitarPatterns())patterns.add(juce::String::fromUTF8(p.name.c_str()));else for(const auto& p:fgd::drumPatterns())patterns.add(juce::String::fromUTF8(p.name.c_str()));if(track<3){patterns.add("* Random riff *");patterns.add("* User pattern *");}choice("GROOVE",patterns,e.pattern+1,[](auto& o,int v){o.pattern=v-1;o.patternAuto=false;});
    // apply() re-renders and refreshes the GROOVE box (refreshFromProject): no rebuild needed.
    for(int direction:{-1,1})action(direction<0?"<":">",[this,direction]{
        const int track=owner.selectedTrack;int count=track<3?(int)sgk::groovePatterns().size():track==3?(int)fgg::guitarPatterns().size():track==leadTrack?(int)fgl::leadPatterns().size():(int)fgd::drumPatterns().size();
        apply([direction,count](auto& e){e.pattern=e.pattern<0?(direction>0?0:count-1):(e.pattern+direction+count)%count;e.patternAuto=false;});
    });
    choice("GROOVE LENGTH",{"1 bar","2 bars","4 bars"},e.grooveBars==4?2:e.grooveBars-1,[](auto& o,int v){o.grooveBars=v==2?4:v+1;});
    if(bass){juce::StringArray modes;for(int i=0;i<sgk::numBassModes;++i)modes.add(sgk::bassModeName(i));auto c=std::make_unique<juce::ComboBox>();c->addItemList(modes,1);c->setSelectedItemIndex(owner.project.settings.bassMode,juce::dontSendNotification);auto* raw=c.get();c->getProperties().set("fgaControl","BASS LINE");c->onChange=[this,raw]{owner.checkpoint();owner.project.settings.bassMode=raw->getSelectedItemIndex();owner.applyInstrumentSettings(1,false);};addAndMakeVisible(*c);controls.push_back({std::move(c),"BASS LINE",false});choice("BASS FEEL",{"Classic","Sub","Sub + sidechain gaps"},e.bassFeel,[](auto& o,int v){o.bassFeel=v;});}
    if(strings){juce::StringArray modes;for(int i=0;i<sgk::numStringsModes;++i)modes.add(sgk::stringsModeName(i));auto c=std::make_unique<juce::ComboBox>();c->addItemList(modes,1);c->setSelectedItemIndex(owner.project.settings.stringsMode,juce::dontSendNotification);auto* raw=c.get();c->getProperties().set("fgaControl","STRINGS STYLE");c->onChange=[this,raw]{owner.checkpoint();owner.project.settings.stringsMode=raw->getSelectedItemIndex();owner.applyInstrumentSettings(2,false);};addAndMakeVisible(*c);controls.push_back({std::move(c),"STRINGS STYLE",false});}
    knob("SWING",0,150,1,(e.swing<0?owner.project.settings.swing:e.swing)*100,[](auto& o,double v){o.swing=v/100;}," %");knob("HUMANIZE",0,100,1,(e.humanize<0?owner.project.settings.humanize:e.humanize)*100,[](auto& o,double v){o.humanize=v/100;}," %");knob("DENSITY",0,100,1,(e.density<0?owner.project.settings.density:e.density)*100,[](auto& o,double v){o.density=v/100;}," %");knob("VELOCITY",1,127,1,e.velocity,[](auto& o,double v){o.velocity=(int)v;});
    if(piano){knob("GATE",2,200,1,e.gate*100,[](auto& o,double v){o.gate=v/100;}," %");knob("REGISTER",24,108,1,e.centre,[](auto& o,double v){o.centre=(int)v;});knob("STRUM",0,100,1,e.strum*100,[](auto& o,double v){o.strum=v/100;}," %");choice("STRUM DIRECTION",{"Up","Down","Alternate"},e.strumDirection,[](auto& o,int v){o.strumDirection=v;});choice("MOVEMENT",{"Off","Subtle","Lively"},e.movement,[](auto& o,int v){o.movement=v;});auto range=std::make_unique<juce::Slider>(juce::Slider::TwoValueHorizontal,juce::Slider::NoTextBox);range->getProperties().set("fgaControl","Range");range->setRange(0,127,1);range->setMinAndMaxValues(e.rangeLow,e.rangeHigh,juce::dontSendNotification);range->setTooltip(controlTip("RANGE LOW"));auto* rangePtr=range.get();owner.trackGesture(*range,[this]{flushRender();});range->onValueChange=[this,rangePtr]{auto& o=owner.project.tracks[(size_t)owner.selectedTrack].engine;const int low=(int)rangePtr->getMinValue(),high=(int)rangePtr->getMaxValue();if(o.rangeLow==low&&o.rangeHigh==high)return;if(!MainComponent::inGesture(*rangePtr))owner.checkpoint(rangePtr);o.rangeLow=low;o.rangeHigh=high;scheduleRender();};
        // Two-value sliders notify asynchronously. Commit their final values while
        // the gesture is still open, before its render/Undo boundary closes.
        auto rangeEnd=range->onDragEnd;range->onDragEnd=[rangePtr,rangeEnd]{rangePtr->onValueChange();rangeEnd();};addAndMakeVisible(*range);controls.push_back({std::move(range),"Range",false});toggle("Top +8va",e.octaveTop,[](auto& o,bool v){o.octaveTop=v;});toggle("Realism",e.realism,[](auto& o,bool v){o.realism=v;});
        juce::StringArray top,approach,feel;for(int i=0;i<sgk::numTopLines;++i)top.add(sgk::topLineName(i));for(int i=0;i<sgk::numApproachStyles;++i)approach.add(sgk::approachStyleName(i));for(int i=0;i<sgk::numHumanizeStyles;++i)feel.add(sgk::humanizeStyleName(i));choice("TOP LINE",top,e.topLine,[](auto& o,int v){o.topLine=v;});choice("APPROACH",approach,e.approach,[](auto& o,int v){o.approach=v;});choice("HUMANIZE STYLE",feel,e.humanizeStyle,[](auto& o,int v){o.humanizeStyle=v;});knob("EVOLVE",0,32,4,e.evolveBars,[](auto& o,double v){o.evolveBars=(int)v;}," bars");}
    else if(guitar||drum){knob("ACCENTS",0,100,1,e.accent*100,[](auto& o,double v){o.accent=v/100;}," %");if(guitar){knob(lead?"ATTACK DELAY":"STRUM",0,lead?40:80,1,e.strum*80,[](auto& o,double v){o.strum=v/80;}," ms");}else{juce::StringArray notes;for(int n=0;n<128;++n)notes.add(juce::MidiMessage::getMidiNoteName(n,true,true,3)+" / "+juce::String(n));choice("MIDI NOTE",notes,e.midiNote<0?fgd::defaultNote(track-4):e.midiNote,[](auto& o,int v){o.midiNote=v;});toggle("Genre feel",e.genreFeel,[](auto& o,bool v){o.genreFeel=v;});toggle("Bass space",e.bassSpace,[](auto& o,bool v){o.bassSpace=v;});}}
    if(track<3){
        heading("PERFORMANCE");
        knob("Riff seed",0,99999,1,e.riffSeed,[](auto& o,double v){o.riffSeed=(std::uint32_t)v;});
        knob("Humanize seed",0,99999,1,e.humanizeSeed,[](auto& o,double v){o.humanizeSeed=(std::uint32_t)v;});
        action("NEW FEEL",[this]{apply([](auto& o){o.humanizeSeed=(std::uint32_t)juce::Random::getSystemRandom().nextInt({1,100000});});rebuild();});
        if(piano){toggle("Pedal & Expression CC",e.pedalCC,[](auto& o,bool v){o.pedalCC=v;});const int activeCount=activeHarmony(owner.project,owner.selectedSection).chordCount;for(int i=0;i<activeCount;++i)knob("Inversion "+juce::String(i+1),-3,3,1,e.inversions[(size_t)i],[i](auto& o,double v){o.inversions[(size_t)i]=(int)v;});}
    }
    heading("PHRASES / FILLS");juce::StringArray fills{"Mix / automatic"};const int count=track<3?sgk::numFillStyles:lead?fgl::numFillStyles:guitar?fgg::numFillStyles:fgd::numFillStyles;for(int i=0;i<count;++i)fills.add(track<3?sgk::fillStyleName(i):lead?fgl::fillStyleName(i):guitar?fgg::fillStyleName(i):fgd::fillStyleName(i));choice("FILL STYLE",fills,e.fillStyle+1,[](auto& o,int v){o.fillStyle=v-1;});juce::StringArray periods{"Off"};for(int i=1;i<=32;++i)periods.add(juce::String(i)+" bars");choice("FILL EVERY",periods,e.fillEvery,[](auto& o,int v){o.fillEvery=v;});choice("VARIATION EVERY",periods,e.variationEvery,[](auto& o,int v){o.variationEvery=v;});if(drum||guitar)toggle(guitar?(lead?"Resolve after fill":"Strum after fill"):"Crash after fill",e.afterFill,[](auto& o,bool v){o.afterFill=v;});for(size_t i=0;i<4;++i)choice("SEGMENT "+juce::String("ABCD").substring((int)i,(int)i+1),{"A","B","C","D"},e.segments[i],[i](auto& o,int v){o.segments[i]=v;});
    if(track<3){heading("RHYTHM / VELOCITY");auto grid=std::make_unique<PianoStepGrid>(owner);addAndMakeVisible(*grid);controls.push_back({std::move(grid),{},false});
        for(int i=0;i<4;++i){choice("Velocity order "+juce::String("ABCD").substring(i,i+1),{"A","B","C","D"},e.velocityOrder[(size_t)i],[i](auto& o,int v){o.velocityOrder[(size_t)i]=v;});toggle("Lock "+juce::String("ABCD").substring(i,i+1),e.segmentLocked[(size_t)i],[i](auto& o,bool v){o.segmentLocked[(size_t)i]=v;});}
        action(bass?"RND BASS":"RND PIANO",[this]{owner.randomPianoMaterial(false,owner.selectedTrack==1);rebuild();});action("RND VELOCITY",[this]{owner.randomPianoMaterial(true,false);rebuild();});
        heading("Musical tools");for(const auto& pair:std::initializer_list<std::pair<const char*,int>>{{"DNA",1},{"MORPH",2},{"A/B",3},{"VARIANTS",4},{"DEVELOP",9},{"IMPORT MIDI",6},{"LEARN",8}})action(pair.first,[this,tool=pair.second]{owner.showPianoTools(tool);});
    }
    heading("GUIDE SOUND");knob("TONE",0,100,1,e.tone*100,[](auto& o,double v){o.tone=v/100;}," %");
    knob("REVERB",0,100,1,e.reverb*100,[](auto& o,double v){o.reverb=v/100;}," %");
    juce::StringArray sounds;const bool guide=track<2||isManualTrack(track);int soundCount=strings?1:guide?numGuideSounds:isDrumTrack(track)?GuideDrums::numKits:4;
    for(int i=0;i<soundCount;++i)sounds.add(strings?"String ensemble":guide?guideSoundName(i):lead?GuideLead::toneName(i):guitar?GuideGuitar::toneName(i):GuideDrums::kitName(i));
    sharedChoice("Sound",sounds,std::min(owner.project.tracks[(size_t)track].sound,soundCount-1),[this](int value){owner.project.tracks[(size_t)owner.selectedTrack].sound=value;});
    if(piano||bass||strings){
        for(int i=0;i<3;++i)action(i==0?"Piano":i==1?"Bass":"Strings",[this,i]{juce::Component::SafePointer<InstrumentPanel> self(this);juce::MessageManager::callAsync([self,i]{if(self){self->owner.select(i,self->owner.selectedSection);self->owner.showInstrument();}});});
        auto free=std::make_unique<juce::ToggleButton>(tr("Free chords"));free->getProperties().set("fgaControl","Free chords");free->setToggleState(Localisation::setting("freeCircle","1")!="0",juce::dontSendNotification);auto* rawFree=free.get();free->onClick=[this,rawFree]{circle.setFreeMode(rawFree->getToggleState());Localisation::setSetting("freeCircle",rawFree->getToggleState()?"1":"0");};addAndMakeVisible(*free);controls.push_back({std::move(free),{},false});
    }
    if(drum){
        juce::StringArray lanes;for(int i=0;i<13;++i)lanes.add(fgd::laneName(i));
        auto selector=std::make_unique<juce::ComboBox>();selector->addItemList(lanes,1);selector->setSelectedItemIndex(track-4,juce::dontSendNotification);selector->getProperties().set("fgaControl","Drum");auto* raw=selector.get();selector->onChange=[this,raw]{const int track=raw->getSelectedItemIndex()+4;juce::Component::SafePointer<InstrumentPanel> self(this);juce::MessageManager::callAsync([self,track]{if(self){self->owner.select(track,self->owner.selectedSection);self->owner.showInstrument();}});};addAndMakeVisible(*selector);controls.push_back({std::move(selector),{},false});
        auto pads=std::make_unique<DrumPads>(owner);pads->getProperties().set("fgaControl","Drum pads");addAndMakeVisible(*pads);controls.push_back({std::move(pads),{},false});
        action("RND LANE",[this]{owner.regenerate(Scope::clip);});
    }
    if(track<3){knob("CHORUS",0,100,1,e.chorus*100,[](auto& o,double v){o.chorus=v/100;}," %");knob("PUMP",0,100,1,e.pump*100,[](auto& o,double v){o.pump=v/100;}," %");knob("PUMP RELEASE",5,100,1,e.pumpRelease*100,[](auto& o,double v){o.pumpRelease=v/100;}," % beat");choice("Sidechain Rate",{"1/4","1/8","1/2","1/16"},e.pumpRate,[](auto& o,int v){o.pumpRate=v;});choice("Sidechain Source",{"Tempo (internal)","Kick MIDI"},e.pumpSource,[](auto& o,int v){o.pumpSource=v;});}
    if(guitar||drum){heading(guitar?(lead?"LEAD / LANE MIXER":"GUITAR / LANE MIXER"):"DRUM / POCKET");const int lanes=guitar?12:1;for(int i=0;i<lanes;++i){const size_t l=(size_t)i;const juce::String name=guitar?(owner.selectedTrack==leadTrack?fgl::laneShortName(i):fgg::laneShortName(i)):fgd::laneName(track-4);if(guitar){knob(name+" VOLUME",0,200,1,e.laneVolume[l]*100,[l](auto& o,double v){o.laneVolume[l]=v/100;}," %");choice(name+" OCTAVE",{"-2","-1","0","+1","+2"},e.laneOctave[l]+2,[l](auto& o,int v){o.laneOctave[l]=v-2;});toggle(name+" MUTE",e.laneMute[l],[l](auto& o,bool v){o.laneMute[l]=v;});}knob(name+" SWING",0,150,1,e.laneSwing[l]*100,[l](auto& o,double v){o.laneSwing[l]=v/100;}," %");knob(name+" PUSH / PULL",-100,100,1,e.laneShift[l],[l](auto& o,double v){o.laneShift[l]=v;}," ms");}}
    if(guitar){
        action("PLAYING...",[this]{auto e=owner.project.tracks[(size_t)owner.selectedTrack].engine;juce::PopupMenu menu;menu.addItem(1,tr(owner.selectedTrack==leadTrack?"Hold hooks":"Let ring"),true,e.letRing);menu.addItem(2,tr(owner.selectedTrack==leadTrack?"Upper register":"Room for band"),true,e.roomForBand);menu.addItem(3,tr("Push changes"),true,e.pushChanges);juce::Component::SafePointer<InstrumentPanel> self(this);menu.showMenuAsync(juce::PopupMenu::Options(),[self](int id){if(!self||id==0)return;self->apply([id](auto& o){if(id==1)o.letRing=!o.letRing;if(id==2)o.roomForBand=!o.roomForBand;if(id==3)o.pushChanges=!o.pushChanges;});self->rebuild();});});
        if(!lead){
        action("SOLISTA",[this]{if(owner.leadButton.onClick)owner.leadButton.onClick();});
        if(auto* button=dynamic_cast<juce::Button*>(controls.back().component.get())){button->setClickingTogglesState(true);button->setToggleState(owner.project.settings.guitarLead,juce::dontSendNotification);}
        }
        juce::StringArray lanes;for(int i=0;i<12;++i)lanes.add((owner.selectedTrack==leadTrack?fgl::laneShortName(i):fgg::laneShortName(i)));
        sharedChoice(lead?"Lead part":"Guitar part",lanes,guitarLane,[this](int v){guitarLane=v;rebuildAsync();});
        knob("Part level",0,200,1,e.laneLevel[(size_t)guitarLane]*100,[lane=guitarLane](auto& o,double v){o.laneLevel[(size_t)lane]=v/100;}," %");
        knob("Part volume",0,200,1,e.laneVolume[(size_t)guitarLane]*100,[lane=guitarLane](auto& o,double v){o.laneVolume[(size_t)lane]=v/100;}," %");
        choice("Part octave",{"-2","-1","0","+1","+2"},e.laneOctave[(size_t)guitarLane]+2,[lane=guitarLane](auto& o,int v){o.laneOctave[(size_t)lane]=v-2;});
        toggle("Part mute",e.laneMute[(size_t)guitarLane],[lane=guitarLane](auto& o,bool v){o.laneMute[(size_t)lane]=v;});
        auto chords=std::make_unique<ChordSummary>(owner,[this]{owner.showChordMenu();},[this]{
            owner.checkpoint();const auto seed=(std::uint32_t)juce::Random::getSystemRandom().nextInt();
            if(sectionHarmonyEnabled(owner.project,owner.selectedSection)){auto edited=resolveSectionHarmony(owner.project,owner.selectedSection);randomiseHarmony(edited,seed);storeHarmony(owner.project,owner.selectedSection,edited);generate(owner.project,Scope::section,0,owner.selectedSection,0);}
            else{randomiseHarmony(owner.project,seed);generate(owner.project);}
            owner.changed();rebuildAsync();
        });chords->getProperties().set("fgaControl","Chord summary");addAndMakeVisible(*chords);controls.push_back({std::move(chords),{},false});
    }
    if(track>=3)action("NEW FEEL",[this]{apply([](auto& o){o.humanizeSeed=(std::uint32_t)juce::Random::getSystemRandom().nextInt({1,100000});});});
    action("NEW RIFF",[this]{
        const int track=owner.selectedTrack;auto& eng=owner.project.tracks[(size_t)track].engine;
        const auto seed=(std::uint32_t)juce::Random::getSystemRandom().nextInt({1,100000});
        if(track<3&&std::any_of(eng.segmentLocked.begin(),eng.segmentLocked.end(),[](bool locked){return locked;}))owner.randomPianoMaterial(false,track==1);
        else apply([seed](auto& o){o.riffSeed=seed;o.pattern=-1;});
        if(track==0){
            const auto feel=sgk::genreRiffFeel(owner.project.settings.genre);
            owner.project.settings.voicing=feel.voicing;owner.project.settings.extension=feel.extension;owner.project.tracks[0].engine.gate=feel.gate;
            auto& strings=owner.project.tracks[2];
            if(owner.project.settings.stringsMode!=(int)sgk::StringsMode::off&&!strings.locked){strings.engine.riffSeed=seed^0x9E3779B9u;strings.engine.pattern=-1;}
            owner.applyInstrumentSettings(0,true);
        }
        rebuildAsync();
    });
    if(track<3){
        juce::StringArray presets;for(const auto& p:sgk::progressionPresets())presets.add(juce::String(p.category)+" / "+p.name);
        const auto harmony=activeHarmony(owner.project,owner.selectedSection);
        sharedChoice("Ready progressions",presets,-1,[this](int v){if(sectionHarmonyEnabled(owner.project,owner.selectedSection)){auto edited=resolveSectionHarmony(owner.project,owner.selectedSection);chooseProgression(edited,v);storeHarmony(owner.project,owner.selectedSection,edited);}else chooseProgression(owner.project,v);updateCircle();rebuildAsync();});
        action("RANDOM CHORDS",[this]{owner.checkpoint();const auto seed=(std::uint32_t)juce::Random::getSystemRandom().nextInt();if(sectionHarmonyEnabled(owner.project,owner.selectedSection)){auto edited=resolveSectionHarmony(owner.project,owner.selectedSection);randomiseHarmony(edited,seed);storeHarmony(owner.project,owner.selectedSection,edited);generate(owner.project,Scope::section,0,owner.selectedSection,0);}else{randomiseHarmony(owner.project,seed);generate(owner.project);}owner.changed();updateCircle();rebuildAsync();});
        juce::StringArray lengths;for(int i=1;i<=8;++i)lengths.add(juce::String(i));
        sharedChoice("Length",lengths,harmony.chordCount-1,[this](int v){if(sectionHarmonyEnabled(owner.project,owner.selectedSection))owner.project.sections[(size_t)owner.selectedSection].harmony.chordCount=v+1;else owner.project.settings.chordCount=v+1;rebuildAsync();});
        sharedChoice("Each chord",{"1/2 bar","1 bar","2 bars","4 bars"},harmony.chordSteps==8?0:harmony.chordSteps==16?1:harmony.chordSteps==32?2:3,[this](int v){const int steps=8<<v;if(sectionHarmonyEnabled(owner.project,owner.selectedSection))owner.project.sections[(size_t)owner.selectedSection].harmony.chordSteps=steps;else owner.project.settings.chordSteps=steps;});
        for(int i=0;i<8;++i)sharedChoice("Degree "+juce::String(i+1),{"I","ii","iii","IV","V","vi","vii"},harmony.degrees[(size_t)i],[this,i](int v){if(sectionHarmonyEnabled(owner.project,owner.selectedSection)){auto& h=owner.project.sections[(size_t)owner.selectedSection].harmony;h.degrees[(size_t)i]=v;h.freeChords[(size_t)i]=-1;h.manualChords[(size_t)i]=false;}else{owner.project.settings.degrees[(size_t)i]=v;owner.project.settings.freeChords[(size_t)i]=-1;owner.project.settings.manualChords[(size_t)i]=false;}updateCircle();repaint();});
    }
    const bool grid=usesPianoGrid(owner.project,track);
    const bool internal=owner.project.tracks[(size_t)track].instrument=="internal";
    controls.erase(std::remove_if(controls.begin(),controls.end(),[&](const Control& c){
        const auto name=c.component->getProperties()["fgaControl"].toString();
        if(!internal&&(name=="Sound"||name=="TONE"||name=="REVERB"||name=="CHORUS"||name=="PUMP"||name=="PUMP RELEASE"||name=="Sidechain Source"||name=="Sidechain Rate"))return true;
        if(!internal&&(track==3||track==leadTrack)&&(name=="Part volume"||name.endsWith(" VOLUME")))return true;
        if(drum&&name=="Crash after fill"&&track!=4+(int)fgd::Lane::crash)return true;
        if(drum&&name=="Bass space"&&track!=4+(int)fgd::Lane::kick)return true;
        // These edit piano voicings/rhythm, not a named bass line or a sustained pad.
        if(track!=0&&(name=="A/B"||name=="DNA"||name=="MORPH"))return true;
        if(track<3&&!grid) {
            if(dynamic_cast<PianoStepGrid*>(c.component.get()))return true;
            if(name=="GROOVE"||name=="<"||name==">"||name=="GROOVE LENGTH"||name=="DENSITY"
               ||name=="FILL EVERY"||name=="FILL STYLE"||name=="VARIATION EVERY"
               ||name.startsWith("SEGMENT ")||name.startsWith("Velocity order ")||name.startsWith("Lock ")
               ||name=="RND PIANO"||name=="RND BASS"||name=="RND VELOCITY"||name=="IMPORT MIDI"||name=="EVOLVE")return true;
            if(track==2&&(name=="SWING"||name=="HUMANIZE"||name=="NEW FEEL"||name=="NEW RIFF"||name=="Riff seed"||name=="Humanize seed"||name=="Realism"))return true;
        }
        return false;
    }),controls.end());
    headings.erase(std::remove_if(headings.begin(),headings.end(),[&](const auto& h){
        if(track<3&&!grid&&(h.first=="PHRASES / FILLS"||h.first=="Musical tools"||h.first=="PERFORMANCE"||h.first=="RHYTHM / VELOCITY"))return true;
        return !internal&&h.first=="GUIDE SOUND";
    }),headings.end());
    for(auto& h:headings)
        if(track==2&&!grid&&h.first=="STRINGS / GROOVE")h.first="PERFORMANCE";
    circle.setVisible(track<3);   // refreshFromProject() below draws its chords
    {const int activeCount=activeHarmony(owner.project,owner.selectedSection).chordCount;
     for(auto& c:controls){const auto name=c.component->getProperties()["fgaControl"].toString();if(name.startsWith("Degree "))c.component->setEnabled(name.fromLastOccurrenceOf(" ",false,false).getIntValue()<=activeCount);}}
    for(auto& c:controls){const auto name=c.component->getProperties()["fgaControl"].toString();if(auto* b=dynamic_cast<juce::Button*>(c.component.get())){int i=name=="Piano"?0:name=="Bass"?1:name=="Strings"?2:-1;if(i>=0){b->setToggleState(track==i,juce::dontSendNotification);b->setColour(juce::TextButton::buttonOnColourId,i==0?Palette::accent:i==1?Palette::accent2:Palette::strings);b->setConnectedEdges(i==0?juce::Button::ConnectedOnRight:i==2?juce::Button::ConnectedOnLeft:juce::Button::ConnectedOnLeft|juce::Button::ConnectedOnRight);}}}
    translateControls(*this);resized();refreshFromProject();repaint();
}
juce::String InstrumentPanel::layoutProblems()const{
    juce::String problems;
    if(owner.selectedTrack<3){
        const juce::Rectangle<int> content(40,254,256,204);
        for(const auto& c:controls){const auto name=c.component->getProperties()["fgaControl"].toString();
            if(name=="Voicing"||name=="TOP LINE"||name=="MOVEMENT"||name=="Range"||name=="STRUM DIRECTION"||name=="BASS LINE"||name=="BASS FEEL"||name=="STRINGS STYLE")
                if(!c.component->getBounds().isEmpty()&&!content.contains(c.component->getBounds()))problems+="Outside coloured instrument frame: "+name+"\n";
        }
    }
    for(size_t i=0;i<controls.size();++i){const auto& c=controls[i];auto r=c.component->getBounds();auto name=c.component->getProperties()["fgaControl"].toString();if(r.isEmpty()||!getLocalBounds().contains(r))problems+="Outside panel: "+name+"\n";
        for(size_t j=i+1;j<controls.size();++j)if(r.intersects(controls[j].component->getBounds()))problems+="Overlapping controls: "+name+" / "+controls[j].component->getProperties()["fgaControl"].toString()+"\n";
    }
    return problems;
}
// Port of Piano::layoutFull and Drums/Guitar::layout: the instrument owns
// panel composition. The DAW supplies transport, key, routing and the large editor.
void InstrumentPanel::resized(){
    if(getWidth()<100)return;
    cards.clear();for(auto& c:controls)c.component->setBounds({});
    const int W=getWidth();const int track=owner.selectedTrack;const bool piano=track<3,lead=track==leadTrack,guitar=track==3||lead,grid=usesPianoGrid(owner.project,track),internal=owner.project.tracks[(size_t)track].instrument=="internal";
    auto card=[&](const juce::String& title,int x,int y,int w,int h){cards.push_back({title,{x,y,w,h}});};
    auto put=[&](const juce::String& name,int x,int y,int w,int h=28){
        for(auto& c:controls){
            if(c.component->getProperties()["fgaControl"].toString()!=name)continue;
            // Piano::Knob reserves its first 16px for the caption;
            // Drums/Guitar::Knob reserve their last 14px instead.
            const bool pianoKnob=c.knob&&track<3&&!name.startsWith("Inversion ");
            const int captionHeight=pianoKnob?16:14;
            c.component->setBounds(x,y+(pianoKnob?16:0),w,
                                   c.knob?std::max(22,h-captionHeight):h);
            return;
        }
    };
    auto tool=[&](const juce::String& name,int x,int y,int w){put(name,x,y,w,24);};
    if(isManualTrack(track)){
        const auto& mt=owner.project.tracks[(size_t)track];
        if(mt.vocalChops){
            card("VOCAL CHOPS",18,18,W-36,180);put("DENSITY",32,54,100,80);put("GATE",150,54,100,80);put("HUMANIZE",268,54,100,80);
            tool("LOAD SAMPLE",390,70,140);tool("STUDIO",546,70,130);tool("RND LANE",692,70,100);tool("EDIT MIDI",808,70,180);
            if(builtInternal){card("GUIDE SOUND",18,214,W-36,150);put("Sound",32,258,220);put("TONE",274,250,100,80);put("REVERB",392,250,100,80);setSize(W,384);}else setSize(W,218);
        }else if(mt.part==1){
            card("SUB BASS",18,18,W-36,130);tool("RND LANE",32,64,110);tool("EDIT MIDI",156,64,180);
            if(builtInternal){card("GUIDE SOUND",18,164,W-36,170);put("Sound",32,212,200);put("Sidechain Source",32,262,132,24);put("Sidechain Rate",172,262,92,24);put("TONE",284,204,96,80);put("REVERB",392,204,96,80);put("PUMP",500,204,96,80);put("PUMP RELEASE",608,204,104,80);setSize(W,354);}else setSize(W,168);
        }else if(mt.part==2){
            card("COUNTER MELODY",18,18,W-36,170);put("DENSITY",32,54,100,80);tool("RND LANE",154,70,110);tool("EDIT MIDI",278,70,180);
            if(builtInternal){card("GUIDE SOUND",18,204,W-36,150);put("Sound",32,248,220);put("TONE",274,240,100,80);put("REVERB",392,240,100,80);put("CHORUS",510,240,100,80);setSize(W,374);}else setSize(W,208);
        }else{card("GUIDE SOUND",18,18,W-36,180);put("Sound",32,64,220);put("TONE",274,60,100,80);put("REVERB",392,60,100,80);tool("EDIT MIDI",32,148,220);setSize(W,220);}return;
    }
    const int progHeight=track<3?138:0;
    if(track<3){
        card("PROGRESSION",18,10,W-36,128);
        put("Ready progressions",32,59,134,28);tool("RANDOM CHORDS",174,59,74);put("Length",32,105,94,24);put("Each chord",134,105,180,24);
        tool("VARIANTS",150,17,96);tool("DEVELOP",252,17,72);tool("LEARN",256,59,58);
        const int slotW=(W-346)/8;
        for(int i=0;i<8;++i){const int x=328+i*slotW;put("Degree "+juce::String(i+1),x,101,slotW-8,24);
            if(piano&&track==0){put("Inversion "+juce::String(i+1),x,40,slotW-8,22);for(auto& c:controls)if(c.component->getProperties()["fgaControl"].toString()=="Inversion "+juce::String(i+1))if(auto* slider=dynamic_cast<juce::Slider*>(c.component.get())){slider->setSliderStyle(juce::Slider::IncDecButtons);slider->setTextBoxStyle(juce::Slider::TextBoxLeft,false,32,20);}}
        }
    }
    const int y=progHeight+10;
    if(piano){
        // Extended Piano panels, without the arranger's key, tempo, section menu or track volume.
        const int hw=300,cw=262,sw=internal?252:0,gx=18+hw+10+cw+10,gw=W-gx-18-(internal?sw+10:0);
        card("HARMONY & SCALES",18,y,hw,340);card("CIRCLE OF FIFTHS",328,y,cw,340);
        card(track==2&&!grid?"PERFORMANCE":"GROOVE",gx,y,gw,track==2&&!grid?150:340);
        if(internal)card("GUIDE SOUND",W-sw-18,y,sw,340);
        put("Extensions",32,y+48,125);put("APPROACH",167,y+48,137);
        tool("Piano",32,y+82,90);tool("Bass",122,y+82,90);tool("Strings",212,y+82,90);put("Voicing",40,y+132,150);if(track==0)put("A/B",156,y+114,34,15);put("TOP LINE",198,y+132,98);
        put("BASS LINE",40,y+132,256);put("STRINGS STYLE",40,y+132,256);
        put("REGISTER",40,y+187,76,78);put(lead?"ATTACK DELAY":"STRUM",120,y+187,76,78);
        put("MOVEMENT",202,y+165,94);put("Range",202,y+230,94,24);
        put("Top +8va",32,y+288,128,24);put("STRUM DIRECTION",168,y+286,128,24);
        put("BASS FEEL",40,y+184,256);
        circle.setBounds(338,y+30,cw-20,268);put("Free chords",342,y+308,230,24);
        put("GROOVE",gx+14,y+46,gw-170);tool("<",gx+gw-152,y+50,20);tool(">",gx+gw-132,y+50,20);tool("NEW RIFF",gx+gw-98,y+46,84);
        const int phrase=(gw-38)/2;put("GROOVE LENGTH",gx+14,y+98,phrase);put("VARIATION EVERY",gx+24+phrase,y+98,phrase);
        put("FILL EVERY",gx+14,y+150,(gw-38)*2/5,28);put("FILL STYLE",gx+24+(gw-38)*2/5,y+150,(gw-38)*3/5,28);
        put("NEW FEEL",gx+gw-92,y+186,78,20);put("HUMANIZE STYLE",gx+gw-228,y+186,130,20);
        int k=0;const int feelCount=track==0?5:!grid&&track==1?3:4;for(const auto* n:{"SWING","GATE","VELOCITY","HUMANIZE","DENSITY"}){if(track!=0&&juce::String(n)=="GATE")continue;if(!grid&&juce::String(n)=="DENSITY")continue;if(track==2&&!grid)continue;const int kw=(gw-24)/feelCount;put(n,gx+12+k++*kw,y+218,kw,112);}
        if(track==1&&!grid) {
            const int half=(gw-38)/2;
            put("Riff seed",gx+14,y+98,half,48);put("Humanize seed",gx+24+half,y+98,half,48);
            for(auto& c:controls){const auto name=c.component->getProperties()["fgaControl"].toString();if(name=="Riff seed"||name=="Humanize seed")if(auto* value=dynamic_cast<juce::Slider*>(c.component.get())){value->setSliderStyle(juce::Slider::IncDecButtons);value->setTextBoxStyle(juce::Slider::TextBoxLeft,false,half-36,24);}}
        }
        if(track==2&&!grid)put("VELOCITY",gx+14,y+46,std::min(240,gw-28),72);
        if(internal){
            const int sx=W-sw-4;put("Sound",sx,y+46,224);
            put("TONE",sx+8,y+112,100,72);put("REVERB",sx+124,y+112,100,72);
            put("Sidechain Source",sx,y+210,126,24);put("Sidechain Rate",sx+134,y+210,90,24);
            put("CHORUS",sx,y+242,70,88);put("PUMP",sx+74,y+242,70,88);put("PUMP RELEASE",sx+148,y+242,76,88);
        }
    }else{
        // Drums/Guitar: the original wide groove/ABCD row. Guide sound only while the built-in instrument is assigned.
        card("GROOVE",18,y,W-36,118);
        put("GROOVE",32,y+35,204,30);tool("<",238,y+35,30);tool(">",268,y+35,30);tool("NEW RIFF",188,y+84,110);put("GROOVE LENGTH",308,y+36,104);put("DENSITY",308,y+84,104,30);
        for(int i=0;i<4;++i){const int x=438+i*(W-466)/4;put("SEGMENT "+juce::String("ABCD").substring(i,i+1),x,y+84,(W-490)/4,26);}
        const int my=y+128,part=290,chords=260,sound=internal?262:0,grooveX=18+part+10+chords+10,grooveW=W-grooveX-18-(internal?sound+10:0);
        card(guitar?(lead?"LEAD PART":"GUITAR PART"):"KIT & SOUNDS",18,my,part,186);
        card(guitar?"CHORDS":"DRUM PADS",318,my,chords,186);
        card("GROOVE",grooveX,my,grooveW,186);
        if(internal)card("GUIDE SOUND",W-sound-18,my,sound,186);
        if(guitar){
            if(lead)put("Global octave",180,my+148,114,24);
            if(!lead)tool("SOLISTA",212,my+7,88);put(lead?"Lead part":"Guitar part",32,my+38,164);put("Part mute",238,my+38,56,28);put("Part octave",32,my+88,70,26);put("Part level",182,my+(lead?70:84),56,58);put("Part volume",240,my+(lead?70:84),58,58);put("Chord summary",326,my+28,244,150);
            if(internal){put(lead?"ATTACK DELAY":"STRUM",W-sound+132,my+84,116,24);tool("PLAYING...",W-112,my+6,84);}
            else{put(lead?"ATTACK DELAY":"STRUM",32,my+134,140,24);tool("PLAYING...",32,my+158,140);if(!lead)tool("PLAYING...",206,my+152,90);}
        }
        else{put("Drum",32,my+38,212);tool("RND LANE",256,my+38,38);put("MIDI NOTE",32,my+100,262,26);put("Drum pads",324,my+24,248,156);
            if(!internal){put("Genre feel",32,my+148,120,24);put("Bass space",160,my+148,116,24);}}

        tool("NEW FEEL",grooveX+grooveW-160,my+4,84);put(guitar?(lead?"Resolve after fill":"Strum after fill"):"Crash after fill",grooveX+grooveW-72,my+4,62,24);
        const int half=(grooveW-38)/2;
        put("FILL EVERY",grooveX+14,my+42,half,24);put("VARIATION EVERY",grooveX+24+half,my+42,half,24);
        put("FILL STYLE",grooveX+14,my+84,grooveW-28,24);
        int k=0;for(const auto* n:{"SWING","HUMANIZE","VELOCITY","ACCENTS"}){const int kw=(grooveW-20)/4;put(n,grooveX+8+k++*kw,my+110,kw,72);}
        if(internal){
            const int sx=W-sound-4;put("Sound",sx,my+42,236);
            if(!guitar){put("Genre feel",sx,my+80,116,24);put("Bass space",sx+120,my+80,116,24);}
            put("TONE",sx+8,my+110,100,72);put("REVERB",sx+124,my+110,100,72);
        }
    }
    if(!piano)for(auto& c:controls)if(c.component->getProperties()["fgaControl"].toString()=="DENSITY"||c.component->getProperties()["fgaControl"].toString()=="STRUM"||c.component->getProperties()["fgaControl"].toString()=="ATTACK DELAY")if(auto* slider=dynamic_cast<juce::Slider*>(c.component.get())){slider->setSliderStyle(juce::Slider::LinearHorizontal);slider->setTextBoxStyle(juce::Slider::TextBoxRight,false,48,22);}
    for(auto& c:controls){const auto name=c.component->getProperties()["fgaControl"].toString();if(name=="REGISTER")if(auto* slider=dynamic_cast<juce::Slider*>(c.component.get())){slider->textFromValueFunction=[](double v){return juce::MidiMessage::getMidiNoteName((int)v,true,true,4);};slider->updateText();}if((owner.selectedTrack==3||owner.selectedTrack==leadTrack)&&name.endsWith(" MUTE"))if(auto* button=dynamic_cast<juce::Button*>(c.component.get()))button->setButtonText(tr("Mute"));}
    int bottom=y+(piano?350:324);
    if(piano&&grid){
        card("RHYTHM / VELOCITY",18,bottom,W-36,280);
        int tx=32;for(const auto* n:{"RND PIANO","RND BASS","RND VELOCITY","MORPH","DNA","A/B","IMPORT MIDI"}){bool exists=false;for(const auto& c:controls)exists=exists||c.component->getProperties()["fgaControl"].toString()==n;if(exists&&!(juce::String(n)=="A/B"&&track==0)){tool(n,tx,bottom+31,112);tx+=118;}}
        for(auto& c:controls)if(dynamic_cast<PianoStepGrid*>(c.component.get()))c.component->setBounds(32,bottom+76,W-64,180);
        // Segment order and locks stay beside the rhythm as in the original grid.
        bottom+=290;
        card("PERFORMANCE",18,bottom,W-36,124);
        for(int i=0;i<4;++i){const int x=32+i*164;put("SEGMENT "+juce::String("ABCD").substring(i,i+1),x,bottom+46,72,24);put("Velocity order "+juce::String("ABCD").substring(i,i+1),x+80,bottom+46,72,24);put("Lock "+juce::String("ABCD").substring(i,i+1),x,bottom+80,150,24);}
        put("Riff seed",704,bottom+45,110,50);put("Humanize seed",824,bottom+45,110,50);put("EVOLVE",944,bottom+45,100,50);put("Realism",1052,bottom+42,W-1090,24);put("Pedal & Expression CC",1052,bottom+78,W-1090,24);
        bottom+=134;
    }
    if(isDrumTrack(track)){
        card("DRUM / POCKET",18,bottom,W-36,128);
        const auto name=juce::String(fgd::laneName(track-4));put(name+" SWING",32,bottom+40,110,80);put(name+" PUSH / PULL",154,bottom+40,110,80);
        bottom+=138;
    }
    if(guitar){
        card(lead?"LEAD / LANE MIXER":"GUITAR / LANE MIXER",18,bottom,W-36,internal?490:320);
        const int lw=(W-64)/12;for(int lane=0;lane<12;++lane){const auto name=juce::String((owner.selectedTrack==leadTrack?fgl::laneShortName(lane):fgg::laneShortName(lane)));const int x=32+lane*lw;
            put(name+" PUSH / PULL",x,bottom+72,lw-8,64);put(name+" SWING",x,bottom+160,lw-8,64);
            put(name+" VOLUME",x,bottom+250,lw-8,142);put(name+" OCTAVE",x,bottom+(internal?416:250),lw-8,24);put(name+" MUTE",x,bottom+(internal?454:288),lw-8,24);
            const auto ink=lane<=1?Palette::accent:lane<=4?Palette::accent2:lane<=6?Palette::percussion:lane<=8?Palette::cymbals:Palette::toms;
            for(auto& c:controls){const auto parameter=c.component->getProperties()["fgaControl"].toString();if(parameter.startsWith(name+" "))if(auto* slider=dynamic_cast<juce::Slider*>(c.component.get())){slider->setColour(juce::Slider::rotarySliderFillColourId,ink);if(parameter==name+" VOLUME"){slider->setSliderStyle(juce::Slider::LinearVertical);slider->setColour(juce::Slider::trackColourId,ink);slider->setColour(juce::Slider::thumbColourId,Palette::text);slider->setColour(juce::Slider::backgroundColourId,Palette::field);}}}
        }bottom+=internal?500:330;
    }
    // Every existing parameter has an explicit family section. Missing placement
    // is reported by layoutProblems(), rather than silently creating a new UI grid.
    headingY.resize(headings.size());for(size_t i=0;i<headings.size();++i){headingY[i]=0;for(const auto& c:cards)if(c.title==headings[i].first||(c.title=="GROOVE"&&(headings[i].first.contains("GROOVE")||headings[i].first=="PHRASES / FILLS"))||(c.title=="RHYTHM / VELOCITY"&&headings[i].first=="Musical tools"))headingY[i]=c.bounds.getY();}
    if(getHeight()!=bottom+10)setSize(W,bottom+10);
}
void InstrumentPanel::paint(juce::Graphics& g){
    g.fillAll(Daw::base);
    for(const auto& card:cards){
        const bool piano=owner.selectedTrack<3;
        const auto area=card.bounds;
        const auto r=area.toFloat();
        const float radius=Daw::panelRadius;
        g.setColour(Daw::surface);g.fillRoundedRectangle(r,radius);
        g.setColour(juce::Colours::black.withAlpha(.5f));g.drawRoundedRectangle(r.reduced(.5f),radius,1);
        if(piano){
            // Piano::drawPanel has its own smaller, letter-spaced title.
            auto head=area.reduced(14,8).removeFromTop(16).toFloat();
            g.setColour(Palette::accent);g.fillRoundedRectangle(head.getX(),head.getCentreY()-5,2.5f,10,1);
            auto font=FamilyTheme::font(11,true);font.setExtraKerningFactor(.12f);
            g.setFont(font);g.setColour(Palette::text.withAlpha(.85f));
            g.drawText(tr(card.title),head.withTrimmedLeft(9),juce::Justification::centredLeft);
            if(card.title=="HARMONY & SCALES"){
                const auto ink=owner.selectedTrack==0?Palette::accent:owner.selectedTrack==1?Palette::accent2:Palette::strings;
                const auto frame=juce::Rectangle<float>((float)area.getX()+14,(float)area.getY()+106,272,220);
                g.setColour(ink.withAlpha(.06f));g.fillRoundedRectangle(frame,6);
                g.setColour(ink.withAlpha(.7f));g.drawRoundedRectangle(frame.reduced(.5f),6,1.2f);
            }
        }else{
            // Drums/Guitar::drawPanel: the original title and rounded tick.
            g.setColour(Palette::accent);g.fillRoundedRectangle((float)area.getX()+12,(float)area.getY()+11,3,12,1);
            g.setColour(Palette::text.withAlpha(.92f));g.setFont(FamilyTheme::font(11.5f,true));
            g.drawText(tr(card.title).toUpperCase(),area.withHeight(34).withTrimmedLeft(21).withTrimmedRight(12),juce::Justification::centredLeft);
        }
    }
    if(owner.selectedTrack>=3)for(const auto& card:cards)if(card.title=="GROOVE"&&card.bounds.getHeight()==118){
        const auto& e=owner.project.tracks[(size_t)owner.selectedTrack].engine;
        for(int part=0;part<4;++part){const int x=432+part*(getWidth()-466)/4;auto r=juce::Rectangle<float>((float)x,(float)card.bounds.getY()+18,(float)(getWidth()-466)/4-8,96);
            g.setColour(Palette::field);g.fillRoundedRectangle(r,6);g.setColour(Palette::panelEdge);g.drawRoundedRectangle(r.reduced(.5f),6,1);g.setColour(Palette::panelEdge.brighter(.2f));g.fillRoundedRectangle(r.reduced(10,0).withHeight(3).translated(0,2),1.5f);
            g.setColour(Palette::dim);g.setFont(FamilyTheme::font(11,true));g.drawText(juce::String(part+1)+"  "+tr("Bar"),r.reduced(10,6).withHeight(18),juce::Justification::centred);
            g.setColour(Palette::text);g.setFont(FamilyTheme::font(24,true));g.drawText(juce::String::charToString('A'+e.segments[(size_t)part]),r.withTrimmedTop(25).withTrimmedLeft(8).withWidth(30).withHeight(36),juce::Justification::centred);
            const double duration=e.grooveBars;for(const auto& n:owner.clip().notes)if(n.start>=part*duration&&n.start<(part+1)*duration){const float dx=r.getX()+44+(float)((n.start-part*duration)/duration*(r.getWidth()-56));g.setColour(Palette::accent.withAlpha(.4f+.6f*n.velocity/127.f));g.fillRoundedRectangle(dx,r.getY()+29+(n.lane%4)*6.f,3,4,1);}
        }
    }
    if(owner.selectedTrack<3)for(const auto& card:cards)if(card.title=="GROOVE"){g.setColour(Palette::dim);g.setFont(FamilyTheme::font(11,true));g.drawText(tr("FEEL"),card.bounds.getX()+14,card.bounds.getY()+186,140,20,juce::Justification::centredLeft);}
    if((owner.selectedTrack==3||owner.selectedTrack==leadTrack))for(const auto& card:cards)if((card.title=="GUITAR / LANE MIXER"||card.title=="LEAD / LANE MIXER")){const int lw=(getWidth()-64)/12;for(int lane=0;lane<12;++lane){const int x=32+lane*lw;auto r=juce::Rectangle<float>((float)x-2,(float)card.bounds.getY()+32,(float)lw-4,owner.project.tracks[(size_t)owner.selectedTrack].instrument=="internal"?450.f:280.f);g.setColour(Palette::field);g.fillRoundedRectangle(r,5);const auto ink=lane<=1?Palette::accent:lane<=4?Palette::accent2:lane<=6?Palette::percussion:lane<=8?Palette::cymbals:Palette::toms;g.setColour(ink);g.fillRoundedRectangle(r.withHeight(3).reduced(6,0),1.5f);g.setColour(Palette::text);g.setFont(FamilyTheme::font(10.5f,true));g.drawText(tr((owner.selectedTrack==leadTrack?fgl::laneShortName(lane):fgg::laneShortName(lane))),r.withTrimmedTop(5).withHeight(16),juce::Justification::centred);}}
    for(const auto& c:controls){if(c.component->getWidth()==0||dynamic_cast<PianoStepGrid*>(c.component.get())||dynamic_cast<DrumPads*>(c.component.get()))continue;auto r=c.component->getBounds();if(c.caption=="ATTACK DELAY"){g.setColour(Palette::dim);g.setFont(FamilyTheme::font(10,true));g.drawText(tr(c.caption),r.withY(r.getY()-14).withHeight(12),juce::Justification::centredLeft);continue;}if(c.caption=="HUMANIZE STYLE"||(c.caption=="Guitar part"||c.caption=="Lead part")||(owner.selectedTrack>=3&&(c.caption=="GROOVE"||(c.caption=="STRUM"||c.caption=="ATTACK DELAY"))))continue;if(c.caption.startsWith("Degree ")||c.caption.startsWith("Inversion ")||(owner.selectedTrack>=3&&c.caption.startsWith("SEGMENT ")))continue;g.setColour(Palette::dim);auto captionFont=FamilyTheme::font(owner.selectedTrack<3?10.f:11.f,true);if(owner.selectedTrack<3)captionFont.setExtraKerningFactor(.08f);g.setFont(captionFont);auto caption=c.caption;if(caption.startsWithIgnoreCase("Part "))caption=caption.substring(5);if((owner.selectedTrack==3||owner.selectedTrack==leadTrack))for(int lane=0;lane<12;++lane){auto prefix=juce::String((owner.selectedTrack==leadTrack?fgl::laneShortName(lane):fgg::laneShortName(lane)))+" ";if(caption.startsWith(prefix))caption=caption.substring(prefix.length());}g.drawText(tr(caption).toUpperCase(),r.getX(),c.knob?(owner.selectedTrack<3?r.getY()-16:r.getBottom()):r.getY()-17,r.getWidth(),owner.selectedTrack<3?16:14,c.knob?juce::Justification::centred:juce::Justification::centredLeft);}
    if(owner.selectedTrack<3){const auto& names=owner.cachedChordNames();const int sw=(getWidth()-346)/8;for(size_t i=0;i<8;++i){auto card=juce::Rectangle<float>((float)(326+(int)i*sw),28,(float)(sw-4),104);g.setColour(Palette::field.withAlpha(i<names.size()?1.f:.45f));g.fillRoundedRectangle(card,6);g.setColour(Palette::panelEdge);g.drawRoundedRectangle(card,6,1);if(i>=names.size())continue;g.setColour(Palette::text);g.setFont(FamilyTheme::font(14,true));g.drawText(juce::String::fromUTF8(names[i].c_str()),328+(int)i*sw,67,sw-8,22,juce::Justification::centred);}}
}
}
