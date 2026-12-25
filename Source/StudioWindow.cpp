// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "StudioWindow.h"
#include "SampleNoteAnalysis.h"
#include "MainComponent.h"
#include "StudioIO.h"
#include "FileStamp.h"
#include "Localisation.h"
#include "StudioTheme.h"
namespace fga {
namespace {
juce::String studioTip(const juce::String& name){
    static const std::pair<const char*,const char*> tips[]{
        {"LOAD SAMPLE","Load an audio file into this track without changing its MIDI."},
        {"OPEN PRESET","Open a sampler preset with its sample and playback settings."},
        {"SAVE PRESET","Save the sample and sampler settings as a portable preset."},
        {"RESET SAMPLE","Restore sampler defaults, keeping the sample file, MIDI and track mix. Undo restores your edits."},
        {"AUTO SLICE","Cut the sample at attacks or into equal pieces and map the slices to consecutive keyboard notes."},
        {"WRITE SLICE MIDI","Replace the selected clip notes with slice triggers in their original timing. Undo restores the clip."},
        {"REVERSE","Play the sample or each slice backwards."},
        {"LOOP","Repeat the loop region while a key is held in gate mode."},
        {"ZERO CROSSING","Snap trim edges and slice markers to nearby zero crossings to reduce clicks."},
        {"TEMPO SYNC","Follow the song tempo using Source BPM, independently of note pitch."},
        {"FILTER","Enable the low-pass filter. Cutoff and resonance shape the sample tone."},
        {"START","Sample trim start, as a fraction of the full file: 0 is the beginning."},
        {"END","Sample trim end, as a fraction of the full file: 1 is the end."},
        {"LOOP START","Beginning of the repeated region inside the sample trim."},
        {"LOOP END","End of the repeated region inside the sample trim."},
        {"CROSSFADE (s)","Blend the loop edges over this many seconds to soften the seam."},
        {"FADE IN (s)","Fade in each sample or slice over this many seconds."},
        {"FADE OUT (s)","Fade out near the end of each sample or slice."},
        {"SHAPE","Scale the waveform by the volume envelope. The envelope is shown only while selected."},
        {"ROOT NOTE","MIDI note that plays the sample at its original pitch."},
        {"TRANSPOSE","Transpose the sample and all slices by semitones."},
        {"FINE (cents)","Fine-tune pitch in cents. 100 cents equals one semitone."},
        {"VOICES","Maximum simultaneous sample voices. Older voices are replaced at this limit."},
        {"ATTACK (s)","Time for the amplitude envelope to reach full level."},
        {"DECAY (s)","Time for the amplitude envelope to fall to the sustain level."},
        {"SUSTAIN","Level held after the attack and decay stages."},
        {"RELEASE (s)","Fade time after releasing a key in gate mode."},
        {"VELOCITY","How much MIDI velocity changes sample loudness."},
        {"CUTOFF (Hz)","Low-pass cutoff frequency: lower values remove more high frequencies."},
        {"RESONANCE","Emphasize frequencies around the filter cutoff."},
        {"GAIN (dB)","Level of this sample or audio clip, before the track fader. 0 dB leaves it unchanged."},
        {"SOURCE BPM","Original sample tempo, used by tempo sync and slice MIDI timing."},
        {"SLICE SENSITIVITY","Higher sensitivity detects more attacks when slicing by transients."},
        {"FIRST SLICE NOTE","MIDI note assigned to the first slice; following slices use consecutive notes."},
        {"COLLECT & SAVE","Copy used samples beside the project and save a portable project with relative paths."},
        {"RELINK SAMPLES","Find missing sample files by content or by a unique matching filename."},
    };
    for(const auto& entry:tips)if(name==entry.first)return entry.second;return name;
}
// Wheel gestures navigate Studio; changing a parameter requires a drag or typed value.
void protectScrollGestures(juce::Component& component){
    if(auto* slider=dynamic_cast<juce::Slider*>(&component))slider->setScrollWheelEnabled(false);
    if(auto* menu=dynamic_cast<juce::ComboBox*>(&component))menu->setScrollWheelEnabled(false);
    for(auto* child:component.getChildren())protectScrollGestures(*child);
}
class StudioTabsTheme : public StudioLookAndFeel {
public:
    int getTabButtonBestWidth(juce::TabBarButton& b,int)override{return std::max(116,(int)juce::GlyphArrangement::getStringWidth(StudioStyle::caps(),b.getButtonText())+32);}
    void drawTabButton(juce::TabBarButton& b,juce::Graphics& g,bool hover,bool)override{auto area=b.getLocalBounds();Daw::fillElevatedSurface(g,area.toFloat(),b.isFrontTab()?StudioStyle::surfaceHi:hover?StudioStyle::control:StudioStyle::chrome);g.setFont(StudioStyle::caps());g.setColour(b.isFrontTab()?StudioStyle::text:StudioStyle::textDim);g.drawText(b.getButtonText(),area.reduced(8),juce::Justification::centred);if(b.isFrontTab()){g.setColour(StudioStyle::accent);g.fillRect(area.removeFromBottom(2));}}
    void drawTabAreaBehindFrontButton(juce::TabbedButtonBar&,juce::Graphics& g,int w,int h)override{g.setColour(StudioStyle::line);g.drawHorizontalLine(h-1,0,(float)w);}
};
class SamplerSurface : public juce::Component {
public:
    std::vector<std::pair<juce::String,juce::Rectangle<int>>> cards;
    void paint(juce::Graphics& g)override{
        g.fillAll(StudioStyle::base);
        for(const auto& card:cards){auto area=card.second.toFloat();Daw::fillElevatedSurface(g,area,StudioStyle::surface,StudioStyle::panelRadius);g.setColour(StudioStyle::line);g.drawRoundedRectangle(area.reduced(.5f),StudioStyle::panelRadius,1);StudioStyle::drawCaps(g,tr(card.first),card.second.reduced(14,8).removeFromTop(18),StudioStyle::textDim);}

    }
};
class StudioKeyboard : public juce::MidiKeyboardComponent,public juce::SettableTooltipClient {
public:
    explicit StudioKeyboard(juce::MidiKeyboardState& state):MidiKeyboardComponent(state,horizontalKeyboard){setColour(whiteNoteColourId,StudioStyle::text);setColour(blackNoteColourId,StudioStyle::lcd);setColour(keyDownOverlayColourId,StudioStyle::accent.withAlpha(.8f));setColour(mouseOverKeyOverlayColourId,StudioStyle::accent.withAlpha(.22f));setWantsKeyboardFocus(true);}
    std::array<bool,128> playing{};int firstMapped=0,lastMapped=127;bool sliceMapping=false;
    void mappedRange(int first,int last,bool slices){if(first!=firstMapped||last!=lastMapped||sliceMapping!=slices){firstMapped=first;lastMapped=last;sliceMapping=slices;repaint();}}
    bool mouseDownOnKey(int note,const juce::MouseEvent&)override{return note>=firstMapped&&note<=lastMapped;}
    bool mouseDraggedToKey(int note,const juce::MouseEvent&)override{return note>=firstMapped&&note<=lastMapped;}
    void showNotes(const std::array<bool,128>& notes){if(notes!=playing){playing=notes;repaint();}}
    void drawWhiteNote(int note,juce::Graphics& g,juce::Rectangle<float> area,bool down,bool over,juce::Colour line,juce::Colour text)override{MidiKeyboardComponent::drawWhiteNote(note,g,area,down||playing[(size_t)note],over,line,text);if(note<firstMapped||note>lastMapped){g.setColour(StudioStyle::base.withAlpha(.7f));g.fillRect(area);}else if(sliceMapping){g.setColour(StudioStyle::accent.withAlpha(.3f));g.fillRect(area.withTrimmedTop(area.getHeight()*.75f));}}
    void drawBlackNote(int note,juce::Graphics& g,juce::Rectangle<float> area,bool down,bool over,juce::Colour fill)override{MidiKeyboardComponent::drawBlackNote(note,g,area,down||playing[(size_t)note],over,fill);if(note<firstMapped||note>lastMapped){g.setColour(StudioStyle::base.withAlpha(.5f));g.fillRect(area);}else if(sliceMapping){g.setColour(StudioStyle::accent.withAlpha(.5f));g.fillRect(area.withTrimmedTop(area.getHeight()*.75f));}}
};
class PitchReadout final:public juce::Label {public:std::function<void()> onClick;void mouseUp(const juce::MouseEvent& e)override{juce::Label::mouseUp(e);if(onClick)onClick();}};
class Waveform : public juce::Component,public juce::SettableTooltipClient,public juce::FileDragAndDropTarget,public juce::DragAndDropTarget {
public:
    enum class Grip { start, end, fadeIn, fadeOut, attack, decay, sustain, release };
    std::shared_ptr<const SampleAsset> asset;
    bool showNoteOverlay=false;std::vector<SampleNoteRegion> noteRegions;
    SamplerSettings settings;
    double projectBpm=120;
    double zoom=1,scroll=0;bool dragHighlight=false,shapeWave=false,gate=true,fadeOutActive=true;
    std::function<void(juce::File)> onDrop;
    std::array<bool,128> playing{};
    std::function<void(const SamplerSettings&)> onEdit;
    std::function<void()> onGesture;
    std::function<void(double,bool)> onMarker;
    bool gripPosition(Grip grip,float& x,float& y) const {
        if(!asset||(!shapeWave&&grip!=Grip::start&&grip!=Grip::end))return false;const double sec=fileSeconds();
        auto place=[&](double fraction,float yy){x=xOf(fraction);y=yy;return true;};
        switch(grip){
        case Grip::start:return place(settings.start,(plotTop()+plotBottom())*.5f);
        case Grip::end:return place(settings.end,(plotTop()+plotBottom())*.5f);
        case Grip::fadeIn:return place(std::clamp(settings.start+settings.fadeIn/sec,settings.start,settings.end),(float)plotBottom());
        case Grip::fadeOut:if(!fadeOutActive)return false;return place(std::clamp(settings.end-settings.fadeOut/sec,settings.start,settings.end),(float)plotBottom());
        case Grip::attack:{const double f=std::clamp(settings.start+settings.attack/sec,settings.start,settings.end);return place(f,yGain(previewGain(f)));}
        case Grip::decay:{const double f=std::clamp(settings.start+(settings.attack+settings.decay)/sec,settings.start,settings.end);return place(f,yGain(previewGain(f)));}
        case Grip::release:if(!gate)return false;{const double f=std::clamp(settings.end-settings.release/sec,settings.start,settings.end);return place(f,yGain(previewGain(f)));}
        case Grip::sustain:{const double from=std::clamp(settings.start+(settings.attack+settings.decay)/sec,settings.start,settings.end);const double to=gate?std::clamp(settings.end-settings.release/sec,from,settings.end):settings.end;const double f=(from+to)*.5;return place(f,yGain(previewGain(f)));}
        }
        return false;
    }
    void beginPointer(juce::Point<float> p,juce::ModifierKeys mods){
        armed=false;gestured=false;edit=Edit::none;if(!asset)return;
        if(shapeBounds().contains(p)&&!mods.isRightButtonDown()&&!mods.isShiftDown()){shapeWave=!shapeWave;Localisation::setSetting("studio.amplitudeEnvelope",shapeWave?"1":"0");repaint();return;}
        if((mods.isShiftDown()||mods.isRightButtonDown())&&onMarker){onMarker(position(p.x),mods.isRightButtonDown());return;}
        if(p.y<26)return;dragSlice=sliceAt(p);edit=hit(p);if(edit==Edit::none)return;armed=true;press=p;anchorCurve=curveOf(edit);
    }
    void dragPointer(juce::Point<float> p,bool moved){
        if(!armed||edit==Edit::none||!asset||!onEdit)return;
        if(!moved&&std::hypot(p.x-press.x,p.y-press.y)<4.)return;
        if(!gestured){gestured=true;if(onGesture)onGesture();}
        auto next=settings;const double sec=fileSeconds();double f=position(p.x);
        if(next.snap&&(edit==Edit::start||edit==Edit::end))f=snapSamplePoint(*asset,f);
        const auto q=[](double v,double step){return std::round(v/step)*step;};
        const double bent=std::clamp(anchorCurve+(press.y-p.y)/72.,-1.,1.);
        switch(edit){
        case Edit::slice:{if(dragSlice<0||dragSlice>=next.sliceCount)return;const double lo=dragSlice>0?next.slices[(size_t)dragSlice-1]+.000002:next.start;const double hi=dragSlice+1<next.sliceCount?next.slices[(size_t)dragSlice+1]-.000002:next.end-.000002;if(hi<lo)return;f=snapSlicePoint(*asset,f,next,projectBpm);if(next.sliceSnapBeats>0&&(f<lo||f>hi))return;next.slices[(size_t)dragSlice]=std::clamp(f,lo,hi);break;}
        case Edit::start:next.start=q(f,.00001);break;case Edit::end:next.end=q(f,.00001);break;
        case Edit::fadeIn:next.fadeIn=std::clamp(q((f-next.start)*sec,.001),0.,2.);break;
        case Edit::fadeOut:next.fadeOut=std::clamp(q((next.end-f)*sec,.001),0.,2.);break;
        case Edit::attack:next.attack=std::clamp(q((f-next.start)*sec,.001),0.,10.);break;
        case Edit::decay:next.decay=std::clamp(q((f-next.start)*sec-next.attack,.001),0.,10.);break;
        case Edit::release:next.release=std::clamp(q((next.end-f)*sec,.001),.001,20.);break;
        case Edit::sustain:next.sustain=std::clamp(q(gainAtY(p.y),.01),0.,1.);break;
        case Edit::bendFadeIn:next.fadeInCurve=bent;break;case Edit::bendFadeOut:next.fadeOutCurve=bent;break;
        case Edit::bendAttack:next.attackCurve=bent;break;case Edit::bendDecay:next.decayCurve=bent;break;case Edit::bendRelease:next.releaseCurve=bent;break;
        case Edit::none:break;
        }
        next.normalise();settings=next;onEdit(next);
    }
    double sourcePosition(double fraction)const{
        if(!settings.reverse||fraction<settings.start||fraction>=settings.end)return fraction;
        double from=settings.start,to=settings.end;
        if(settings.mode==2&&settings.sliceCount>0){auto begin=settings.slices.begin(),last=begin+settings.sliceCount;auto next=std::upper_bound(begin,last,fraction);if(next==begin)return fraction;from=*(next-1);if(next!=last)to=*next;}
        return std::clamp(from+to-fraction-(asset?1./std::max(1,asset->frames):0.),from,to);
    }
    void paint(juce::Graphics& g)override{
        g.fillAll(StudioStyle::well);if(dragHighlight){g.setColour(StudioStyle::accent);g.drawRect(getLocalBounds(),2);}
        if(!asset||asset->peaks.empty()){g.setColour(StudioStyle::textDim);g.setFont(StudioStyle::font(13));g.drawText(tr("Drop an audio file here or choose Load Sample."),getLocalBounds(),juce::Justification::centred);return;}
        const int top=26,bottom=getHeight()-8,height=bottom-top;const float centre=(top+bottom)*.5f;
        Daw::fillElevatedSurface(g,{0.f,0.f,(float)getWidth(),(float)top},StudioStyle::chrome);
        const int ticks=getWidth()<520?4:8;for(int i=0;i<=ticks;++i){const int px=i*getWidth()/ticks;const double sec=(scroll+(double)i/(ticks*zoom))*asset->seconds();g.setColour(StudioStyle::line);g.drawVerticalLine(px,(float)top,(float)bottom);g.setColour(StudioStyle::textDim);g.setFont(StudioStyle::font(Daw::small));g.drawText(juce::String(sec,sec<10?2:1)+" s",px+5,3,std::max(1,getWidth()/ticks-8),18,juce::Justification::centredLeft);}
        auto shape=shapeBounds();g.setColour(shapeWave?StudioStyle::accent:StudioStyle::control);g.fillRoundedRectangle(shape,StudioStyle::radius);g.setColour(shapeWave?StudioStyle::accent:StudioStyle::line);g.drawRoundedRectangle(shape,StudioStyle::radius,1);g.setColour(shapeWave?StudioStyle::onAccent:StudioStyle::text);g.setFont(StudioStyle::font(Daw::small));g.drawFittedText(tr("AMPLITUDE ENVELOPE"),shape.getSmallestIntegerContainer().reduced(4,0),juce::Justification::centred,1);
        g.setColour(StudioStyle::lineStrong);g.drawHorizontalLine((int)centre,0,(float)getWidth());
        if(settings.mode==2)for(int i=0;i<settings.sliceCount;++i)if(playing[(size_t)(settings.sliceBase+i)]){g.setColour(StudioStyle::accent.withAlpha(.25f));const double end=i+1<settings.sliceCount?settings.slices[(size_t)i+1]:settings.end;g.fillRect(xOf(settings.slices[(size_t)i]),(float)top,xOf(end)-xOf(settings.slices[(size_t)i]),(float)height);}
        for(int pass=0;pass<(shapeWave?2:1);++pass)for(int pixel=0;pixel<getWidth();++pixel){const double frac=std::clamp(scroll+(double)pixel/(zoom*std::max(1,getWidth())),0.,1.);const bool inside=frac>=settings.start&&frac<=settings.end;if(shapeWave&&pass==0&&inside)continue;if(shapeWave&&pass==1&&!inside)continue;const size_t i=std::min(asset->peaks.size()-1,(size_t)(sourcePosition(frac)*(asset->peaks.size()-1)));const auto peak=asset->peaks[i];const float env=shapeWave&&inside?(float)previewGain(frac):1.f;g.setColour(shapeWave&&pass==0?StudioStyle::accent.withAlpha(.28f):StudioStyle::accent);g.drawVerticalLine(pixel,centre-.44f*height*peak[1]*env,centre-.44f*height*peak[0]*env);}
        if(showNoteOverlay){for(const auto& region:noteRegions){const float x=xOf(region.start),right=xOf(region.end);if(right<0||x>getWidth())continue;const auto bounds=juce::Rectangle<float>(x,(float)top+8,std::max(1.f,right-x),22);g.setColour(StudioStyle::accent.withAlpha(.2f));g.fillRect(bounds);g.setColour(StudioStyle::accent);g.setFont(StudioStyle::font(10,true));if(bounds.getWidth()>20)g.drawFittedText(sampleRegionLabel(region.notes),bounds.reduced(3,0).toNearestInt(),juce::Justification::centredLeft,1);}}
        if(settings.loop){g.setColour(StudioStyle::solo.withAlpha(.8f));g.drawRect(xOf(settings.loopStart),(float)top+5,xOf(settings.loopEnd)-xOf(settings.loopStart),(float)height-10,1.5f);}
        g.setFont(StudioStyle::font(10,true));if(settings.mode==2)for(int i=0;i<settings.sliceCount;++i){const float px=xOf(settings.slices[(size_t)i]);g.setColour(StudioStyle::textDim);g.drawVerticalLine((int)px,(float)top,(float)bottom);if(settings.sliceCount/zoom<32){g.setColour(StudioStyle::text);g.fillRect(px,(float)top,16.f,13.f);g.setColour(StudioStyle::base);g.drawText(juce::String(i+1),(int)px,top,16,13,juce::Justification::centred);}}
        if(shapeWave){juce::Path env;bool drawing=false;g.setColour(StudioStyle::accent.withAlpha(.16f));
        for(int pixel=0;pixel<getWidth();++pixel){const double frac=position((float)pixel);if(frac<settings.start||frac>settings.end){drawing=false;continue;}const float y=yGain(previewGain(frac));g.drawVerticalLine(pixel,y,(float)plotBottom());if(!drawing){env.startNewSubPath((float)pixel,y);drawing=true;}else env.lineTo((float)pixel,y);}
        g.setColour(StudioStyle::accent);g.strokePath(env,juce::PathStrokeType(1.6f));}
        g.setColour(StudioStyle::lineStrong);g.drawLine(xOf(settings.start),(float)plotBottom(),xOf(settings.end),(float)plotBottom(),1.f);
        for(double point:{settings.start,settings.end}){const float raw=xOf(point);if(raw<-3||raw>getWidth()+3)continue;const float px=std::clamp(raw,1.f,getWidth()-2.f);g.setColour(StudioStyle::accent);g.drawVerticalLine((int)px,(float)top,(float)bottom);g.fillRect(px-3,(float)top,6.f,6.f);}
        if(shapeWave)for(auto grip:{Grip::fadeIn,Grip::fadeOut,Grip::attack,Grip::decay,Grip::sustain,Grip::release})drawGrip(g,grip);
    }
    void mouseMove(const juce::MouseEvent& e)override{const auto kind=e.y<26?Edit::none:hit(e.position);const bool vertical=kind==Edit::sustain||kind==Edit::bendFadeIn||kind==Edit::bendFadeOut||kind==Edit::bendAttack||kind==Edit::bendDecay||kind==Edit::bendRelease;setMouseCursor(shapeBounds().contains(e.position)?juce::MouseCursor::PointingHandCursor:vertical?juce::MouseCursor::UpDownResizeCursor:kind==Edit::none?juce::MouseCursor::NormalCursor:juce::MouseCursor::LeftRightResizeCursor);}
    void mouseDown(const juce::MouseEvent& e)override{beginPointer(e.position,e.mods);}
    void mouseDrag(const juce::MouseEvent& e)override{if(e.mods.isShiftDown()||e.mods.isRightButtonDown())return;dragPointer(e.position,e.mouseWasDraggedSinceMouseDown()||e.getDistanceFromDragStart()>=4);}
    void mouseUp(const juce::MouseEvent&)override{armed=false;edit=Edit::none;}
    void zoomAt(double factor,float pointer){const double fraction=std::clamp((double)pointer/std::max(1,getWidth()),0.,1.),anchor=scroll+fraction/zoom;zoom=std::clamp(zoom*factor,1.,32.);scroll=std::clamp(anchor-fraction/zoom,0.,1.-1./zoom);repaint();}
    void mouseWheelMove(const juce::MouseEvent& e,const juce::MouseWheelDetails& wheel)override{
        if(!asset)return;
        if(e.mods.isShiftDown()||std::abs(wheel.deltaX)>std::abs(wheel.deltaY)){scroll=std::clamp(scroll-(wheel.deltaX+wheel.deltaY)*.35/zoom,0.,1.-1./zoom);repaint();}
        else zoomAt(std::exp(std::clamp(wheel.deltaY*2.5f,-1.f,1.f)),e.position.x);
    }
    void mouseMagnify(const juce::MouseEvent& e,float scale)override{if(asset&&std::isfinite(scale)&&scale>0)zoomAt(scale,e.position.x);}
    void mouseDoubleClick(const juce::MouseEvent&)override{zoom=1;scroll=0;armed=false;edit=Edit::none;repaint();}
    bool isInterestedInDragSource(const juce::DragAndDropTarget::SourceDetails& d)override{auto text=d.description.toString();return text.startsWith(SampleBrowser::dragPrefix)&&isInterestedInFileDrag({text.substring((int)juce::String(SampleBrowser::dragPrefix).length())});}
    void itemDragEnter(const juce::DragAndDropTarget::SourceDetails&)override{dragHighlight=true;repaint();}
    void itemDragExit(const juce::DragAndDropTarget::SourceDetails&)override{dragHighlight=false;repaint();}
    void itemDropped(const juce::DragAndDropTarget::SourceDetails& d)override{if(isInterestedInDragSource(d))filesDropped({d.description.toString().substring((int)juce::String(SampleBrowser::dragPrefix).length())},0,0);}
    bool isInterestedInFileDrag(const juce::StringArray& files)override{return onDrop&&files.size()==1&&juce::File::isAbsolutePath(files[0])&&juce::File(files[0]).existsAsFile()&&juce::File(files[0]).hasFileExtension("wav;aif;aiff;flac;ogg;mp3");}
    void fileDragEnter(const juce::StringArray&,int,int)override{dragHighlight=true;repaint();}
    void fileDragExit(const juce::StringArray&)override{dragHighlight=false;repaint();}
    void filesDropped(const juce::StringArray& files,int,int)override{dragHighlight=false;repaint();if(isInterestedInFileDrag(files))onDrop(juce::File(files[0]));}
private:
    enum class Edit { none, slice, start, end, fadeIn, fadeOut, attack, decay, sustain, release, bendFadeIn, bendFadeOut, bendAttack, bendDecay, bendRelease };
    int dragSlice=-1;
    Edit edit=Edit::none;bool armed=false,gestured=false;juce::Point<float> press;double anchorCurve=0;
    double fileSeconds()const{return std::max(asset->seconds(),1e-9);}
    float xOf(double p)const{return (float)((p-scroll)*zoom*std::max(1,getWidth()));}
    double position(float x)const{return std::clamp(scroll+(double)x/(zoom*std::max(1,getWidth())),0.,1.);}
    int plotTop()const{return 30;}
    int plotBottom()const{return std::max(plotTop()+8,getHeight()-12);}
    float yGain(double gain)const{gain=std::clamp(gain,0.,1.);return (float)plotBottom()-(float)(gain*(plotBottom()-plotTop()));}
    double gainAtY(float y)const{return std::clamp(((double)plotBottom()-y)/std::max(1,plotBottom()-plotTop()),0.,1.);}
    juce::Rectangle<float> shapeBounds()const{return {(float)getWidth()-174.f,4.f,168.f,18.f};}
    double previewGain(double fraction)const{
        if(!asset)return 0;const double sec=fileSeconds(),a=settings.start*sec,b=settings.end*sec,D=b-a,t=fraction*sec;if(D<=1e-9||t<a||t>b)return 0;const double u=t-a,sustain=std::clamp(settings.sustain,0.,1.);
        auto rise=[&](double x){if(settings.attack>1e-6&&x<settings.attack)return sampleEnvelopeCurve(x/settings.attack,settings.attackCurve);const double dec=settings.attack+settings.decay;if(settings.decay>1e-6&&x<dec)return 1.+(sustain-1.)*sampleEnvelopeCurve((x-settings.attack)/settings.decay,settings.decayCurve);return sustain;};
        double amp=rise(u);
        if(gate&&settings.release>1e-6){const double off=std::max(0.,D-settings.release);if(u>=off)amp=rise(off)*(1.-sampleEnvelopeCurve((u-off)/settings.release,settings.releaseCurve));}
        if(settings.fadeIn>1e-6)amp*=sampleEnvelopeCurve(std::clamp(u/settings.fadeIn,0.,1.),settings.fadeInCurve);
        if(fadeOutActive&&settings.fadeOut>1e-6)amp*=sampleEnvelopeCurve(std::clamp((D-u)/settings.fadeOut,0.,1.),settings.fadeOutCurve);
        return std::clamp(amp,0.,1.);
    }
    Edit segmentAt(double fraction)const{
        if(!asset||fraction<=settings.start||fraction>=settings.end)return Edit::none;const double sec=fileSeconds(),u=(fraction-settings.start)*sec,D=(settings.end-settings.start)*sec;
        struct Piece { Edit edit; double from,to; };Piece pieces[5];int count=0;auto add=[&](Edit e,double from,double to){if(to-from>1e-4&&count<5)pieces[count++]={e,from,to};};
        if(settings.fadeIn>1e-4)add(Edit::bendFadeIn,0,settings.fadeIn);if(settings.attack>1e-4)add(Edit::bendAttack,0,settings.attack);if(settings.decay>1e-4)add(Edit::bendDecay,settings.attack,settings.attack+settings.decay);
        if(gate&&settings.release>1e-4)add(Edit::bendRelease,std::max(0.,D-settings.release),D);if(fadeOutActive&&settings.fadeOut>1e-4)add(Edit::bendFadeOut,std::max(0.,D-settings.fadeOut),D);
        Edit best=Edit::none;double bestLen=1e9;for(int i=0;i<count;++i)if(u>=pieces[i].from-1e-4&&u<=pieces[i].to+1e-4){const double len=std::max(1e-4,pieces[i].to-pieces[i].from);if(len<bestLen){bestLen=len;best=pieces[i].edit;}}
        if(best!=Edit::none)return best;const double from=settings.attack+settings.decay,to=gate?std::max(from,D-settings.release):D;return u>=from&&u<=to?Edit::sustain:Edit::none;
    }
    int sliceAt(juce::Point<float> p)const{if(settings.mode!=2||p.y<26)return -1;for(int i=settings.sliceCount-1;i>=0;--i){const float x=xOf(settings.slices[(size_t)i]);if(juce::Rectangle<float>(x,26,16,13).contains(p)||(i>0&&std::abs(p.x-x)<5.f))return i;}return -1;}
    Edit hit(juce::Point<float> p)const{
        if(!asset||p.y<26)return Edit::none;float x=0,y=0;auto near=[&](Grip g){return gripPosition(g,x,y)&&std::hypot(p.x-x,p.y-y)<=9.;};
        if(sliceAt(p)>=0)return Edit::slice;
        if(near(Grip::fadeIn))return Edit::fadeIn;if(near(Grip::fadeOut))return Edit::fadeOut;if(near(Grip::attack))return Edit::attack;if(near(Grip::decay))return Edit::decay;if(near(Grip::sustain))return Edit::sustain;if(near(Grip::release))return Edit::release;
        if(std::abs(p.x-xOf(settings.start))<=6.f)return Edit::start;if(std::abs(p.x-xOf(settings.end))<=6.f)return Edit::end;return shapeWave?segmentAt(position(p.x)):Edit::none;
    }
    double curveOf(Edit e)const{switch(e){case Edit::bendFadeIn:return settings.fadeInCurve;case Edit::bendFadeOut:return settings.fadeOutCurve;case Edit::bendAttack:return settings.attackCurve;case Edit::bendDecay:return settings.decayCurve;case Edit::bendRelease:return settings.releaseCurve;default:return 0;}}
    void drawGrip(juce::Graphics& g,Grip grip)const{float x=0,y=0;if(!gripPosition(grip,x,y)||x<-12||x>getWidth()+12)return;const bool hot=armed&&((grip==Grip::fadeIn&&edit==Edit::fadeIn)||(grip==Grip::fadeOut&&edit==Edit::fadeOut)||(grip==Grip::attack&&edit==Edit::attack)||(grip==Grip::decay&&edit==Edit::decay)||(grip==Grip::sustain&&edit==Edit::sustain)||(grip==Grip::release&&edit==Edit::release));auto r=juce::Rectangle<float>(grip==Grip::sustain?14.f:8.f,8.f).withCentre({x,y});g.setColour(hot?StudioStyle::text:StudioStyle::accent);g.fillRoundedRectangle(r,2.f);g.setColour(StudioStyle::onAccent);g.drawRoundedRectangle(r.reduced(.5f),2.f,1.f);}
};
struct MediaTask : juce::Thread,private juce::Timer {
    Project source,result;juce::File destination;bool collect;RelinkResult relink;
    juce::Result status=juce::Result::ok();std::function<void(juce::Result,Project,RelinkResult)> done;
    MediaTask(Project p,juce::File f,bool c):Thread("Project media"),source(std::move(p)),destination(f),collect(c),alert(tr(c?"COLLECT & SAVE":"RELINK SAMPLES"),{},juce::MessageBoxIconType::NoIcon){}
    ~MediaTask()override{stopTimer();signalThreadShouldExit();stopThread(-1);}
    void cancel(){signalThreadShouldExit();alert.exitModalState(0);alert.setVisible(false);}
    void launchThread(){alert.addProgressBarComponent(displayProgress);alert.addButton(tr("Cancel"),0,juce::KeyPress(juce::KeyPress::escapeKey));alert.setAlwaysOnTop(true);alert.centreWithSize(440,140);alert.setVisible(true);alert.enterModalState(true,nullptr,false);if(!startThread())status=juce::Result::fail("Cannot start media worker.");startTimer(30);}
    void run()override{auto cancel=[this]{return threadShouldExit();};result=source;status=collect?collectProjectMedia(source,destination,result,cancel,[this](double p){progress.store(p);}):relinkProjectMedia(result,destination,relink,cancel);}
private:
    void timerCallback()override{
        displayProgress=progress.load();
        if(isThreadRunning()){if(!alert.isCurrentlyModal(false))signalThreadShouldExit();return;}
        stopTimer();alert.exitModalState(1);alert.setVisible(false);if(done)done(status,std::move(result),relink);
    }
    std::atomic<double> progress{0};double displayProgress=0;juce::AlertWindow alert;
};
}
class StudioWindow::Panel : public juce::Component,private juce::Timer,private juce::MidiKeyboardState::Listener {
public:
    explicit Panel(MainComponent& o):owner(o),tabs(juce::TabbedButtonBar::TabsAtTop),keyboard(keys),sampleKeyboard(keys){
        setLookAndFeel(&tabTheme);addAndMakeVisible(target);addAndMakeVisible(tabs);tabs.setLookAndFeel(&tabTheme);tabs.setOutline(0);tabs.setTabBarDepth(36);
        samplerTab.addAndMakeVisible(samplerPort);samplerTab.addAndMakeVisible(performance);samplerPort.setViewedComponent(&sampler,false);tabs.addTab(tr("SAMPLER"),StudioStyle::surface,&samplerTab,false);tabs.addTab(Localisation::upper(tr("Recording")),StudioStyle::surface,&record,false);tabs.addTab(tr("MEDIA"),StudioStyle::surface,&media,false);
        target.onChange=[this]{owner.audio.stopSampleAudition();if(owner.audio.isRecording())finish();releasePads();keys.allNotesOff(0);setTarget(target.getSelectedId()-1);if(!selected())return;owner.select(track,owner.selectedSection);owner.audio.setMidiMonitor(track,monitor.getToggleState());refresh();};
        for(auto* b:{&samplePlay,&sampleStop})performance.addAndMakeVisible(b);
        performance.addAndMakeVisible(sampleRepeat);
        Localisation::bindText(samplePlay,"PLAY SAMPLE");Localisation::bindText(sampleStop,"STOP");Localisation::bindText(sampleRepeat,"AUDITION LOOP");
        samplePlay.setColour(juce::TextButton::buttonColourId,StudioStyle::accent);
        Localisation::bindTip(samplePlay,"Listen to this sample alone with the current sampler settings, before the track mixer. Song playback stops; edits are heard live.");
        Localisation::bindTip(sampleStop,"Stop sample audition without changing the song position or sampler settings.");
        Localisation::bindTip(sampleRepeat,"Repeat the sample for continuous sound editing. This does not change the sampler loop setting.");
        samplePlay.onClick=[this]{owner.audio.monitorSamplePitch(track,true);lastTab=tabs.getCurrentTabIndex();releasePads();keys.allNotesOff(0);owner.audio.startSampleAudition(track,sampleRepeat.getToggleState());refresh();};
        sampleStop.onClick=[this]{owner.audio.stopSampleAudition();refresh();};
        sampleRepeat.setToggleState(Localisation::setting("studio.auditionLoop","0")=="1",juce::dontSendNotification);
        wave.shapeWave=Localisation::setting("studio.amplitudeEnvelope","0")=="1";
        sampleRepeat.onClick=[this]{Localisation::setSetting("studio.auditionLoop",sampleRepeat.getToggleState()?"1":"0");owner.audio.setSampleAuditionLoop(sampleRepeat.getToggleState());};
        performance.addAndMakeVisible(sampleKeyboard);performance.addAndMakeVisible(sampleNote);performance.addAndMakeVisible(samplePitch);performance.addAndMakeVisible(noteMapButton);noteMapButton.onClick=[this]{toggleNoteMap();};Localisation::bindTip(noteMapButton,"Show or hide estimated notes and chords on the original sample waveform. This is an approximate analysis, not a MIDI transcription.");pitchMode=std::clamp(Localisation::setting("samplePitchMode","0").getIntValue(),0,2);samplePitch.onClick=[this]{pitchMode=(pitchMode+1)%3;Localisation::setSetting("samplePitchMode",pitchMode);updateNotes();};performance.addAndMakeVisible(sampleInput);performance.addAndMakeVisible(sampleMonitor);sampler.addAndMakeVisible(wave);sampler.addAndMakeVisible(sampleIdentity);sampler.addAndMakeVisible(sampleDetails);sampleIdentity.setFont(StudioStyle::font(Daw::body,true));sampleDetails.setFont(StudioStyle::font(Daw::small));sampleDetails.setColour(juce::Label::textColourId,StudioStyle::textDim);sampleDetails.setJustificationType(juce::Justification::centredLeft);
        wave.onDrop=[this](juce::File file){if(!selected()||owner.audio.isRecording()||owner.audio.isAudioRecording()||busy)return;owner.loadSampleFile(track,file);refresh();};
        Localisation::bindTip(wave,"Wheel or pinch to zoom; double-click to fit. Select Amplitude envelope to show its curve. Drag numbered slice markers to resize slices. Shift-click adds a slice; right-click removes one.");wave.onMarker=[this](double point,bool remove){
            if(!wave.asset||!selected())return;auto& settings=selected()->sampler;
            const double at=snapSlicePoint(*wave.asset,point,settings,owner.project.settings.bpm);
            if(remove&&settings.sliceCount==0)return;
            if(!remove){if(settings.sliceCount>=128-settings.sliceBase||at>=settings.end-.000001)return;
                for(int i=0;i<settings.sliceCount;++i)if(std::abs(settings.slices[(size_t)i]-at)<.000001)return;}
            owner.checkpoint();
            if(remove){auto first=settings.slices.begin(),last=first+settings.sliceCount;auto it=std::min_element(first,last,[point](double a,double b){return std::abs(a-point)<std::abs(b-point);});std::move(it+1,last,it);--settings.sliceCount;}
            else settings.slices[(size_t)settings.sliceCount++]=at;
            settings.mode=2;commit();
        };wave.onGesture=[this]{if(selected())owner.checkpoint();};wave.onEdit=[this](const SamplerSettings& next){if(!selected())return;selected()->sampler=next;commit();};
        button(sampler,"LOAD SAMPLE",[this]{choose("LOAD SAMPLE","*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3",false,[this](juce::File f){owner.loadSampleFile(track,f);refresh();});});
        button(sampler,"OPEN PRESET",[this]{choose("OPEN PRESET","*.fgs",false,[this](juce::File f){owner.loadSamplePreset(track,f);refresh();});});
        button(sampler,"SAVE PRESET",[this]{if(!owner.audio.sampleAsset(track))return;choose("SAVE PRESET","*.fgs",true,[this](juce::File f){if(!selected())return;SamplerPreset p{selected()->sampler,selected()->sampleRoot,sampleFile(*selected()),juce::String(selected()->sampleHash)};auto r=saveSamplerPreset(p,f.withFileExtension("fgs"));owner.message(r.wasOk()?"Preset saved":r.getErrorMessage(),r.failed());});});
        button(sampler,"RESET SAMPLE",[this]{resetSample();});
        sampler.addAndMakeVisible(sliceMethod);const juce::StringArray sliceMethods{"Transients","4 equal slices","8 equal slices","16 equal slices","32 equal slices","64 equal slices"};sliceMethod.addItemList(sliceMethods,1);Localisation::bindItems(sliceMethod,sliceMethods);sliceMethod.setSelectedId(1,juce::dontSendNotification);sliceMethod.onChange=[this]{if(!updating&&selected()&&owner.audio.sampleAsset(track))sliceSample(true);else refresh();};
        sampler.addAndMakeVisible(sampleMode);const juce::StringArray modes{"Classic / gate","One-shot","Slices"};sampleMode.addItemList(modes,1);Localisation::bindItems(sampleMode,modes);Localisation::bindTip(sampleMode,"Gate follows key length; one-shot plays to the end; slices maps each detected piece to a separate key.");sampleMode.onChange=[this]{const int mode=sampleMode.getSelectedId()-1;if(updating||!selected()||selected()->sampler.mode==mode)return;owner.checkpoint();selected()->sampler.mode=mode;if(mode==2&&selected()->sampler.sliceCount==0){sliceSample(false);return;}commit();};


        toggle(sampler,"REVERSE",&SamplerSettings::reverse);toggle(sampler,"LOOP",&SamplerSettings::loop);toggle(sampler,"ZERO CROSSING",&SamplerSettings::snap);toggle(sampler,"TEMPO SYNC",&SamplerSettings::sync);toggle(sampler,"FILTER",&SamplerSettings::filter);
        scalar("START",&SamplerSettings::start,0,1,.00001);scalar("END",&SamplerSettings::end,.00001,1,.00001);scalar("LOOP START",&SamplerSettings::loopStart,0,1,.00001);scalar("LOOP END",&SamplerSettings::loopEnd,.00001,1,.00001);
        scalar("CROSSFADE (s)",&SamplerSettings::crossfade,0,.25,.001);scalar("FADE IN (s)",&SamplerSettings::fadeIn,0,2,.001);scalar("FADE OUT (s)",&SamplerSettings::fadeOut,0,2,.001);
        integer("ROOT NOTE",nullptr,0,127);integer("TRANSPOSE",&SamplerSettings::transpose,-48,48);scalar("FINE (cents)",&SamplerSettings::fine,-100,100,.1);integer("VOICES",&SamplerSettings::polyphony,1,32);
        scalar("ATTACK (s)",&SamplerSettings::attack,0,10,.001);scalar("DECAY (s)",&SamplerSettings::decay,0,10,.001);scalar("SUSTAIN",&SamplerSettings::sustain,0,1,.01);scalar("RELEASE (s)",&SamplerSettings::release,.001,20,.001);
        scalar("VELOCITY",&SamplerSettings::velocity,0,1,.01);scalar("CUTOFF (Hz)",&SamplerSettings::cutoff,20,20000,1);scalar("RESONANCE",&SamplerSettings::resonance,0,1,.01);scalar("SOURCE BPM",&SamplerSettings::sourceBpm,30,300,.1);scalar("SLICE SENSITIVITY",&SamplerSettings::sensitivity,0,1,.01);integer("FIRST SLICE NOTE",&SamplerSettings::sliceBase,0,127);scalar("GAIN (dB)",&SamplerSettings::gainDb,-24,24,.1);
        button(sampler,"AUTO SLICE",[this]{sliceSample(true);});samplerButtons.back()->setColour(juce::TextButton::buttonColourId,StudioStyle::accent);
        button(sampler,"WRITE SLICE MIDI",[this]{auto asset=owner.audio.sampleAsset(track);if(!selected()||!asset||selected()->locked)return;auto& s=selected()->sampler;if(!s.sliceCount)return;owner.select(track,owner.selectedSection);owner.ensureTimelineClip();if(owner.clip().locked){owner.message(tr("Unlock the clip before writing slice MIDI."),true);return;}owner.checkpoint();auto& c=owner.clip();c.notes.clear();c.loopSource.clear();c.loopLength=0;s.mode=2;for(int i=0;i<s.sliceCount&&s.sliceBase+i<=127;++i){const double at=(s.slices[(size_t)i]-s.start)*asset->seconds()*s.sourceBpm/60.,nextAt=((i+1<s.sliceCount?s.slices[(size_t)i+1]:s.end)-s.start)*asset->seconds()*s.sourceBpm/60.;if(at>=owner.clipLength())break;c.notes.push_back({at,std::clamp(nextAt-at,1./32.,owner.clipLength()-at),s.sliceBase+i,100,0});}owner.changed(true,track);owner.piano.fitNotes();owner.updateSizes();refresh();});
        sampler.addAndMakeVisible(sliceGrid);sliceGrid.addItemList({"Snap off","Zero crossing","1/32","1/16 triplet","1/16","1/8 triplet","1/8","Beat","2 beats","Bar","2 bars","4 bars"},1);
        sliceGrid.setScrollWheelEnabled(false);sliceGrid.setTooltip("Slice grid follows project BPM, playback pitch and Tempo Sync. Snap off permits precise manual cuts; grid origin is trim start.");
        sliceGrid.onChange=[this]{if(updating||!selected())return;owner.checkpoint();auto& s=selected()->sampler;const int id=sliceGrid.getSelectedId();s.sliceSnapBeats=id>2?sliceGridBeats[(size_t)(id-3)]:0;s.snap=id==2;commit();};
        addAndMakeVisible(importLimits);importLimits.setButtonText(tr("LIMITS"));importLimits.onClick=[this]{owner.showSampleImportLimits();};
        addAndMakeVisible(cancelImport);cancelImport.setButtonText(tr("CANCEL LOAD"));cancelImport.onClick=[this]{owner.cancelSampleImport();refresh();};
        performance.addAndMakeVisible(sliceBank);sliceBank.onChange=[this]{releasePads();refresh();};
        for(int i=0;i<16;++i){auto* pad=control<juce::TextButton>(performance);pads[(size_t)i]=pad;pad->onStateChange=[this,pad,i]{const bool down=pad->isDown()&&pad->isEnabled()&&pad->isVisible()&&selected()!=nullptr;if(down==padHeld[(size_t)i])return;padHeld[(size_t)i]=down;if(down){padTracks[(size_t)i]=track;padNotes[(size_t)i]=selected()->sampler.sliceBase+std::max(0,sliceBank.getSelectedId()-1)*16+i;}owner.audio.liveMidi(padTracks[(size_t)i],down?juce::MidiMessage::noteOn(1,padNotes[(size_t)i],.85f):juce::MidiMessage::noteOff(1,padNotes[(size_t)i]));};}
        Localisation::bindText(trimSilence,"TRIM SILENCE");performance.addAndMakeVisible(trimSilence);Localisation::bindTip(trimSilence,"Move START and END to where the sound begins and ends, removing silence before and after it. Audio clips on the timeline follow. Undo restores it.");
        trimSilence.onClick=[this]{if(!selected()||!owner.audio.sampleAsset(track)||owner.editingRestricted())return;owner.checkpoint();if(!owner.trimSampleSilence(track)){owner.undo(false);owner.message(tr("No silence to trim at the start or end."));refresh();return;}commit();owner.message(tr("Silence trimmed. Undo restores it."));};
        Localisation::bindText(extractGroove,"EXTRACT GROOVE");Localisation::bindText(copyDetected,"NOTES TO MIDI");performance.addAndMakeVisible(extractGroove);performance.addAndMakeVisible(copyDetected);Localisation::bindTip(extractGroove,"Extract timing and accents from sample slices; apply to unlocked generated parts");Localisation::bindTip(copyDetected,"Copy the estimated spectral note map to a new MIDI track. Analyse with NOTES first.");
        extractGroove.onClick=[this]{if(!selected()||!wave.asset||selected()->sampler.sliceCount<2){owner.message(tr("Detect at least two slices first."),true);return;}owner.checkpoint();auto& settings=owner.project.settings;settings.grooveOffsets.fill(0);settings.grooveAccents.fill(1);std::array<int,16> counts{};std::array<double,16> sums{};const auto& s=selected()->sampler;for(int i=0;i<s.sliceCount;++i){const double beat=(s.slices[(size_t)i]-s.start)*wave.asset->seconds()*s.sourceBpm/60.;const double grid=std::round(beat*4)/4;const int slot=((int)std::llround(grid*4)%16+16)%16;settings.grooveOffsets[(size_t)slot]+=std::clamp(beat-grid,-.125,.125);const int frame=std::clamp((int)(s.slices[(size_t)i]*wave.asset->frames),0,wave.asset->frames-1);sums[(size_t)slot]+=wave.asset->audio.getMagnitude(frame,std::min((int)(wave.asset->rate*.02),wave.asset->frames-frame));++counts[(size_t)slot];}double peak=0;for(int i=0;i<16;++i)if(counts[(size_t)i]){settings.grooveOffsets[(size_t)i]/=counts[(size_t)i];sums[(size_t)i]/=counts[(size_t)i];peak=std::max(peak,sums[(size_t)i]);}for(int i=0;i<16;++i)if(counts[(size_t)i]&&peak>0)settings.grooveAccents[(size_t)i]=std::clamp(.5+.5*sums[(size_t)i]/peak,.1,1.5);settings.grooveEnabled=true;generate(owner.project);owner.changed();};
        copyDetected.onClick=[this]{if(!wave.asset||!noteMapReady||wave.noteRegions.empty()){owner.message(tr("Use NOTES to analyse the sample first."),true);return;}if(owner.project.tracks.size()>=maxTracks){owner.message(tr("Maximum track count reached."),true);return;}owner.checkpoint();const int index=owner.project.addMidiTrack();if(index<0)return;auto& t=owner.project.tracks[(size_t)index];t.name=tr("Detected notes (estimated)").toStdString();t.freeTimeline=true;Clip c;c.position=owner.project.sectionStart(owner.selectedSection);const double beats=wave.asset->seconds()*owner.project.bpmAt(c.position)/60.;const double from=selected()->sampler.start,to=selected()->sampler.end;c.span=(to-from)*beats;for(const auto& r:wave.noteRegions){const double a=std::max(from,r.start),b=std::min(to,r.end);if(b<=a)continue;for(int note:r.notes)c.notes.push_back({(a-from)*beats,(b-a)*beats,std::clamp(note,0,127),96,0});}if(c.notes.empty()){owner.undo(false);return;}t.clips={c};owner.changed();owner.select(index,owner.selectedSection);owner.showEditor();};
        setupRecording();setupAudioRecording();
        Localisation::bindText(sampleMonitor,"MIDI INPUT");sampleMonitor.onClick=[this]{monitor.setToggleState(sampleMonitor.getToggleState(),juce::dontSendNotification);owner.audio.setMidiMonitor(track,monitor.getToggleState());};
        sampleInput.onChange=[this]{device.setSelectedId(sampleInput.getSelectedId(),juce::sendNotificationSync);};
        samplePitch.setColour(juce::Label::backgroundColourId,StudioStyle::lcd);samplePitch.setColour(juce::Label::outlineColourId,StudioStyle::line);samplePitch.setFont(StudioStyle::font(13,true));samplePitch.setMouseCursor(juce::MouseCursor::PointingHandCursor);samplePitch.setColour(juce::Label::textColourId,StudioStyle::accent);samplePitch.setJustificationType(juce::Justification::centredRight);
        Localisation::bindTip(samplePitch,"Click to cycle last pitch, time-weighted average and dominant note. Average also shows the dominant note. A = 440 Hz; noise and polyphonic audio may have no stable pitch.");
        sampleNote.setFont(StudioStyle::font(13,true));sampleNote.setColour(juce::Label::textColourId,StudioStyle::textDim);sampleNote.setJustificationType(juce::Justification::centredRight);
        Localisation::bindTip(sampleInput,"Choose the MIDI keyboard that plays this sample.");Localisation::bindTip(sampleMonitor,"Enable the selected MIDI input for this sample. The on-screen keyboard always works.");
        Localisation::bindTip(target,"Choose a sample track. Recording also accepts instrument and MIDI tracks.");Localisation::bindTip(sliceMethod,"Choose attacks or equal slices: the selection is applied immediately. Auto slice repeats the analysis.");Localisation::bindTip(sliceBank,"Choose the bank of sixteen slice pads. The keyboard can play every slice.");
        Localisation::bindTip(sampleKeyboard,"Play the sample with the mouse or computer keys A W S E D F T G Y H U J K. In Slices, consecutive notes trigger consecutive pieces.");Localisation::bindTip(keyboard,"Play and record MIDI with the mouse or computer keys A W S E D F T G Y H U J K.");Localisation::bindTip(sampleNote,"Notes currently sounding, including one-shot sample tails and MIDI playback.");

        button(media,"COLLECT & SAVE",[this]{choose("COLLECT & SAVE","*.fga",true,[this](juce::File f){runMedia(f.withFileExtension("fga"),true);});});
        button(media,"RELINK SAMPLES",[this]{choose("RELINK SAMPLES","*",false,[this](juce::File f){runMedia(f,false);},true);});
        media.addAndMakeVisible(mediaInfo);Localisation::bindLabel(mediaInfo,"Collect copies samples beside the project and saves relative paths.\nRelink searches by content hash, or by a unique filename for older projects.\nOriginal samples are preserved.",false);
        Localisation::bind(tabs,[this]{const char* names[]{"SAMPLER","RECORDING","MEDIA"};for(int i=0;i<3;++i)tabs.setTabName(i,tr(names[i]));});
        Localisation::bindItems(countIn,{"No count-in","1 bar count-in","2 bars count-in"});Localisation::bindItems(quantise,{"Quantise off","1/4 notes","1/8 notes","1/16 notes","1/32 notes"});Localisation::bindText(stopButton,"STOP");Localisation::bindText(monitor,"MONITOR");Localisation::bindText(overdub,"OVERDUB");
        for(int i=0;i<4;++i)addAndMakeVisible(samplerButtons[(size_t)i]);
        for(auto* page:std::initializer_list<juce::Component*>{this,&sampler,&performance,&record,&media})protectScrollGestures(*page);if(Localisation::tipsEnabled())tooltips=std::make_unique<juce::TooltipWindow>(this,500);keys.addListener(this);startTimerHz(15);refresh();restoreRecordingSettings();
    }
    ~Panel()override{++*analysisEpoch;setLookAndFeel(nullptr);owner.audio.monitorSamplePitch(-1);owner.audio.stopSampleAudition();tabs.setLookAndFeel(nullptr);stopTimer();saveRecordingSettings();finish();finishAudioTake();releasePads();owner.mediaBusy=false;owner.updateEditingAvailability();owner.audio.setMidiMonitor(track,false);keys.removeListener(this);if(task){task->cancel();owner.retiredJobs.retire(std::move(task));}}
    bool verify(const juce::File& folder){
        auto before=owner.project;const auto originalFile=owner.projectFile;auto undos=owner.undoStack,redos=owner.redoStack;const int selectedTrack=owner.selectedTrack;const bool wasDirty=owner.dirty;owner.audio.stop();
        folder.createDirectory();auto file=folder.getChildFile("Percussion-loop.wav");
        juce::WavAudioFormat wav;std::unique_ptr<juce::AudioFormatWriter> writer(wav.createWriterFor(file.createOutputStream().release(),48000,1,16,{},0));if(!writer)return false;
        juce::AudioBuffer<float> source(1,48000);for(int i=0;i<48000;++i)source.setSample(0,i,.35f*std::sin((float)(i*.0576))*(i%12000<9000?1.f:.03f));writer->writeFromAudioSampleBuffer(source,0,48000);writer.reset();
        tabs.setCurrentTabIndex(1);const bool previousMonitor=monitor.getToggleState();setTarget(maxTracks-1);owner.selectedTrack=4;monitor.setToggleState(true,juce::dontSendNotification);owner.audio.setMidiMonitor(track,true);refresh();owner.audio.liveMidi(-1,juce::MidiMessage::noteOn(1,36,.9f),false);juce::AudioBuffer<float> input(2,512);juce::AudioIODeviceCallbackContext context;owner.audio.audioDeviceIOCallbackWithContext(nullptr,0,input.getArrayOfWritePointers(),2,512,context);const bool targetOk=track==4&&owner.audio.level(4)>.00001f;owner.audio.liveMidi(-1,juce::MidiMessage::noteOff(1,36),false);owner.audio.setMidiMonitor(4,false);monitor.setToggleState(previousMonitor,juce::dontSendNotification);owner.audio.stop();
        setTarget(0);owner.selectedTrack=0;const juce::StringArray dropped{file.getFullPathName()};const bool dropOk=wave.isInterestedInFileDrag(dropped)&&!wave.isInterestedInFileDrag({"unsupported.txt"})&&!wave.isInterestedInFileDrag({file.getFullPathName(),file.getFullPathName()});wave.filesDropped(dropped,0,0);owner.waitForSampleImportForTests();juce::DragAndDropTarget::SourceDetails browserDrop(juce::String(SampleBrowser::dragPrefix)+file.getFullPathName(),&wave,{});const bool browserDropOk=wave.isInterestedInDragSource(browserDrop);wave.itemDropped(browserDrop);owner.waitForSampleImportForTests();tabs.setCurrentTabIndex(0);refresh();
        bool ok=targetOk&&dropOk&&browserDropOk&&wave.asset&&selected()->instrument=="sample";auto old=selected()->sampler;fields[0].slider->setValue(.125,juce::sendNotificationSync);ok=ok&&selected()->sampler.start==.125;owner.undo(false);refresh();ok=ok&&selected()->sampler==old;
        const auto auditionProject=juce::JSON::toString(projectJson(owner.project),false,17);const auto auditionUndo=owner.undoStack.size();const double auditionPosition=owner.audio.position();
        sampleRepeat.setToggleState(true,juce::dontSendNotification);sampleRepeat.onClick();samplePlay.onClick();
        owner.audio.audioDeviceIOCallbackWithContext(nullptr,0,input.getArrayOfWritePointers(),2,512,context);refresh();updateNotes();
        bool auditionOk=owner.audio.isSampleAuditioning()&&!owner.audio.isPlaying()&&input.getMagnitude(0,512)>.001f&&owner.audio.position()==auditionPosition&&sampleKeyboard.playing[(size_t)selected()->sampleRoot]&&!samplePlay.isEnabled()&&sampleStop.isEnabled();
        SamplePitchReading detected;owner.audio.monitorSamplePitch(track,true);for(int n=0;n<80&&detected.hz<=0;++n){owner.audio.audioDeviceIOCallbackWithContext(nullptr,0,input.getArrayOfWritePointers(),2,512,context);detected=owner.audio.samplePitch();}updateNotes();
        bool tunerOk=detected.midi==69&&std::abs(detected.hz-440)<2&&samplePitch.getText().contains(juce::MidiMessage::getMidiNoteName(69,true,true,3));const auto firstDetected=detected;
        selected()->sampler.transpose=12;owner.audio.updateMix(owner.project);owner.audio.monitorSamplePitch(track,true);
        for(int n=0;n<20;++n){owner.audio.audioDeviceIOCallbackWithContext(nullptr,0,input.getArrayOfWritePointers(),2,512,context);detected=owner.audio.samplePitch();}updateNotes();
        tunerOk=tunerOk&&detected.midi==81&&std::abs(detected.hz-880)<3&&samplePitch.getText().contains(juce::MidiMessage::getMidiNoteName(81,true,true,3));selected()->sampler.transpose=old.transpose;owner.audio.updateMix(owner.project);
        const auto analysisProject=juce::JSON::toString(projectJson(owner.project),false,17);const auto analysisUndo=owner.undoStack.size();const int previousPitchMode=pitchMode;
        pitchMode=0;samplePitch.onClick();bool mapOk=pitchMode==1&&samplePitch.getText().contains(tr("AVERAGE PITCH"));samplePitch.onClick();mapOk=mapOk&&pitchMode==2&&samplePitch.getText().contains(tr("DOMINANT PITCH"));pitchMode=previousPitchMode;Localisation::setSetting("samplePitchMode",pitchMode);
        noteMapButton.onClick();const auto analysisUntil=juce::Time::getMillisecondCounterHiRes()+3000.;while(analysingNotes&&juce::Time::getMillisecondCounterHiRes()<analysisUntil)juce::MessageManager::getInstance()->runDispatchLoopUntil(5);
        mapOk=mapOk&&!analysingNotes&&wave.showNoteOverlay&&!wave.noteRegions.empty();
        if(auto output=folder.getChildFile("studio-note-map.png").createOutputStream()){juce::PNGImageFormat png;png.writeImageToStream(wave.createComponentSnapshot(wave.getLocalBounds()),*output);}
        noteMapButton.onClick();mapOk=mapOk&&!wave.showNoteOverlay&&owner.undoStack.size()==analysisUndo&&analysisProject==juce::JSON::toString(projectJson(owner.project),false,17);
        folder.getChildFile("studio-note-analysis.txt").replaceWithText(mapOk?"PASS selectable last/average/dominant pitch; background note map; visible annotation toggle; project and Undo unchanged":"FAIL sample note analysis UI");ok=ok&&mapOk;

        folder.getChildFile("studio-tuner.txt").replaceWithText(tunerOk?"PASS actual sample audio measures A/440 Hz independently of MIDI root; live transpose measures A/880 Hz; Studio displays detected pitch":"FAIL sample tuner integration: first="+juce::String(firstDetected.hz,2)+" Hz/"+juce::String(firstDetected.midi)+" ("+juce::String(firstDetected.confidence,2)+"), transposed="+juce::String(detected.hz,2)+" Hz/"+juce::String(detected.midi)+" ("+juce::String(detected.confidence,2)+")");ok=ok&&tunerOk;
        sampleStop.onClick();owner.audio.audioDeviceIOCallbackWithContext(nullptr,0,input.getArrayOfWritePointers(),2,512,context);auditionOk=auditionOk&&!owner.audio.isSampleAuditioning()&&input.getMagnitude(0,512)==0;
        samplePlay.onClick();endSession();auditionOk=auditionOk&&!owner.audio.isSampleAuditioning();sampleRepeat.setToggleState(false,juce::dontSendNotification);sampleRepeat.onClick();refresh();
        samplePlay.onClick();
        for(int i=0;i<512&&owner.audio.isSampleAuditioning();++i)owner.audio.audioDeviceIOCallbackWithContext(nullptr,0,input.getArrayOfWritePointers(),2,512,context);
        timerCallback();auditionOk=auditionOk&&!owner.audio.isSampleAuditioning()&&samplePlay.isEnabled()&&!sampleStop.isEnabled();
        samplePlay.onClick();auditionOk=auditionOk&&owner.audio.isSampleAuditioning();sampleStop.onClick();
        auditionOk=auditionOk&&auditionProject==juce::JSON::toString(projectJson(owner.project),false,17)&&auditionUndo==owner.undoStack.size()&&!samplePlay.getTooltip().isEmpty()&&!sampleRepeat.getTooltip().isEmpty();
        folder.getChildFile("studio-audition.txt").replaceWithText(auditionOk?"PASS sample Play/Stop/repeat; audible isolated output; note indication; unchanged song position, project and Undo; stop on close":"FAIL sample audition UI");ok=ok&&auditionOk;
        bool detailsOk=target.getNumItems()==1&&target.getItemId(0)==1;juce::String firstFailure;auto stage=[&](const char* name){if(!detailsOk&&firstFailure.isEmpty())firstFailure=name;};stage("sample target list");
        owner.trackInspector.refresh();auto* inspectorSampler=dynamic_cast<juce::TextButton*>(owner.trackInspector.findChildWithID("inspector-sampler"));detailsOk=detailsOk&&inspectorSampler&&inspectorSampler->isVisible();if(inspectorSampler)inspectorSampler->onClick();stage("inspector entry");
        const auto mouse=juce::Desktop::getInstance().getMainMouseSource();const auto time=juce::Time::getCurrentTime();const juce::Point<float> point(wave.getWidth()*.5f,70);
        const auto viewJson=juce::JSON::toString(projectJson(owner.project),false,17);const auto viewUndo=owner.undoStack.size();wave.zoomAt(2,wave.getWidth()*.5f);
        bool instrumentOk=wave.zoom==2&&viewJson==juce::JSON::toString(projectJson(owner.project),false,17)&&owner.undoStack.size()==viewUndo;
        juce::MouseEvent fitEvent(mouse,point,{},1,0,0,0,0,&wave,&wave,time,point,time,1,false);wave.mouseDoubleClick(fitEvent);instrumentOk=instrumentOk&&wave.zoom==1&&wave.scroll==0;
        const int oldMode=selected()->sampler.mode;sampleMode.setSelectedId(2,juce::sendNotificationSync);instrumentOk=instrumentOk&&selected()->sampler.mode==1&&sampleMode.getSelectedId()==2;owner.undo(false);refresh();instrumentOk=instrumentOk&&selected()->sampler.mode==oldMode;
        const auto attackBefore=selected()->sampler.attack;fields[11].slider->setValue(.27,juce::sendNotificationSync);instrumentOk=instrumentOk&&std::abs(selected()->sampler.attack-.27)<1e-9;owner.undo(false);refresh();instrumentOk=instrumentOk&&selected()->sampler.attack==attackBefore;
        bool envelopeOk=true;juce::String envelopeFail;{const auto baseline=selected()->sampler;wave.shapeWave=true;owner.checkpoint();auto mark=[&](const char* why,bool value){if(!value&&envelopeFail.isEmpty())envelopeFail=why;envelopeOk=envelopeOk&&value;};auto& env=selected()->sampler;env.attack=.25;env.decay=.2;env.sustain=.4;env.release=.3;env.fadeIn=.1;env.fadeOut=.15;env.attackCurve=env.decayCurve=env.releaseCurve=env.fadeInCurve=env.fadeOutCurve=0;commit();float ax=0.0f,ay=0.0f,fx=0.0f,fy=0.0f;mark("grips",wave.gripPosition(Waveform::Grip::attack,ax,ay)&&wave.gripPosition(Waveform::Grip::fadeIn,fx,fy));wave.beginPointer({ax,ay},{});wave.dragPointer({ax+50.f,ay},true);mark("attack drag",selected()->sampler.attack>.27);mark("attack knob",std::abs(fields[11].slider->getValue()-selected()->sampler.attack)<1e-6);wave.beginPointer({fx,fy},{});wave.dragPointer({fx+40.f,fy},true);mark("fade drag",selected()->sampler.fadeIn>.12);mark("fade knob",std::abs(fields[5].slider->getValue()-selected()->sampler.fadeIn)<1e-6);const double bendFrac=selected()->sampler.start+(selected()->sampler.fadeIn+selected()->sampler.attack)*.5/wave.asset->seconds();const float bx=(float)((bendFrac-wave.scroll)*wave.zoom*wave.getWidth());wave.beginPointer({bx,80.f},{});wave.dragPointer({bx,20.f},true);mark("curve",selected()->sampler.attackCurve>.4);fields[11].slider->setValue(.55,juce::sendNotificationSync);float kx=0.0f,ky=0.0f;mark("knob grip",wave.gripPosition(Waveform::Grip::attack,kx,ky)&&std::abs(kx-.55f*(float)wave.getWidth())<3.f);float sx=0.0f,sy=0.0f;mark("start grip",wave.gripPosition(Waveform::Grip::start,sx,sy));wave.beginPointer({sx,sy},{});wave.dragPointer({sx+36.f,sy},true);mark("start drag",selected()->sampler.start>baseline.start);for(int n=0;n<8&&!(selected()->sampler==baseline);++n)owner.undo(false);refresh();mark("undo",selected()->sampler==baseline);const auto undos=owner.undoStack.size();const auto json=juce::JSON::toString(projectJson(owner.project),false,17);wave.beginPointer({(float)wave.getWidth()-20.f,10.f},{});mark("shape",!wave.shapeWave&&owner.undoStack.size()==undos&&json==juce::JSON::toString(projectJson(owner.project),false,17));wave.beginPointer({(float)wave.getWidth()-20.f,10.f},{});mark("shape restore",wave.shapeWave);wave.shapeWave=false;}folder.getChildFile("studio-envelope.txt").replaceWithText(envelopeOk?"PASS waveform envelope overlay, handles, curve, knob sync, undo and shape toggle":"FAIL envelope editor: "+envelopeFail);instrumentOk=instrumentOk&&envelopeOk;
        juce::MouseEvent event(mouse,point,{},1,0,0,0,0,&wave,&wave,time,point,time,1,false);juce::MouseWheelDetails wheel{};wheel.deltaY=.2f;
        wave.mouseWheelMove(event,wheel);const double zoomed=wave.zoom,anchored=wave.scroll+.5/wave.zoom;detailsOk=detailsOk&&zoomed>1&&std::abs(anchored-.5)<1e-6;stage("wheel anchor");
        wave.mouseMagnify(event,1.5f);detailsOk=detailsOk&&wave.zoom>zoomed&&std::abs(wave.scroll+.5/wave.zoom-.5)<1e-6;stage("pinch anchor");
        wheel.deltaX=-.15f;wheel.deltaY=0;const double beforePan=wave.scroll;wave.mouseWheelMove(event,wheel);detailsOk=detailsOk&&wave.scroll>beforePan;stage("horizontal pan");
        const auto beforeFit=selected()->sampler;const auto fitUndo=owner.undoStack.size();wave.mouseDown(event);wave.mouseDown(event);wave.mouseDoubleClick(event);detailsOk=selected()->sampler==beforeFit&&owner.undoStack.size()==fitUndo&&detailsOk&&wave.zoom==1&&wave.scroll==0;stage("double-click fit");
        sliceMethod.setSelectedId(4,juce::sendNotificationSync);detailsOk=detailsOk&&selected()->sampler.mode==2&&selected()->sampler.sliceCount==16&&sampleKeyboard.isVisible()&&sampleKeyboard.getHeight()>50&&pads[0]->isVisible();stage("equal slices and keyboard");
        {const auto before=selected()->sampler;const auto undo=owner.undoStack.size();const float x=(float)(before.slices[1]*wave.getWidth());wave.beginPointer({x+2,32},{});wave.dragPointer({x+wave.getWidth()*.08f,32},true);wave.dragPointer({x+wave.getWidth()*.09f,32},true);detailsOk=detailsOk&&selected()->sampler.sliceCount==16&&selected()->sampler.slices[1]>before.slices[1]&&selected()->sampler.slices[1]<before.slices[2]&&owner.undoStack.size()==undo+1;owner.undo(false);refresh();detailsOk=detailsOk&&selected()->sampler==before;stage("slice marker drag and single Undo");
        const double position=before.slices[1]+(before.slices[2]-before.slices[1])*.25;flags[0]->setToggleState(true,juce::dontSendNotification);flags[0]->onClick();detailsOk=detailsOk&&wave.settings.reverse&&std::abs(wave.sourcePosition(position)-(before.slices[1]+before.slices[2]-position-1./wave.asset->frames))<1e-7;owner.undo(false);refresh();detailsOk=detailsOk&&!wave.settings.reverse&&wave.sourcePosition(position)==position;auto shown=wave.settings;wave.settings.mode=0;wave.settings.start=.2;wave.settings.end=.8;wave.settings.reverse=true;detailsOk=detailsOk&&std::abs(wave.sourcePosition(.3)-(.7-1./wave.asset->frames))<1e-7;wave.settings=shown;stage("reverse waveform follows region and slice playback");}

        owner.audio.liveMidi(0,juce::MidiMessage::noteOn(1,36,.8f));owner.audio.audioDeviceIOCallbackWithContext(nullptr,0,input.getArrayOfWritePointers(),2,512,context);updateNotes();detailsOk=detailsOk&&sampleKeyboard.playing[36]&&sampleNote.getText().contains(juce::MidiMessage::getMidiNoteName(36,true,true,3));stage("sounding-note display");
        const auto slicedSettings=selected()->sampler;const auto sourcePath=selected()->instrumentPath;const auto midi=selected()->clips;const auto undoCount=owner.undoStack.size();samplerButtons[3]->onClick();detailsOk=detailsOk&&selected()->sampler.mode==0&&selected()->sampler.sliceCount==0&&selected()->sampler.polyphony==8&&selected()->sampler.start==0&&selected()->instrumentPath==sourcePath&&selected()->clips==midi&&owner.undoStack.size()==undoCount+1;stage("default reset and data preservation");
        owner.undo(false);refresh();detailsOk=detailsOk&&selected()->sampler==slicedSettings;stage("reset undo");
        auto points=detectSampleSlices(*wave.asset,0,1,.7);sliceMethod.setSelectedId(1,juce::dontSendNotification);samplerButtons[4]->onClick();detailsOk=detailsOk&&selected()->sampler.sliceCount==(int)points.size();stage("transient detection");
        sliceMethod.setSelectedId(4,juce::dontSendNotification);samplerButtons[4]->onClick();
        bool tipsOk=(!Localisation::tipsEnabled()||tooltips!=nullptr)&&!sampleKeyboard.getTooltip().isEmpty();if(tooltips){tooltips->displayTip(samplerButtons[4]->getScreenBounds().getCentre(),samplerButtons[4]->getTooltip());tipsOk=tipsOk&&tooltips->isShowing()&&tooltips->getParentComponent()==this;tooltips->hideTip();}for(auto* flag:flags)tipsOk=tipsOk&&!flag->getTooltip().isEmpty();for(auto& field:fields)tipsOk=tipsOk&&field.slider->getTooltip().length()>field.caption->getText().length();for(auto* button:samplerButtons)tipsOk=tipsOk&&!button->getTooltip().isEmpty();
        const auto helpLanguage=Localisation::current();bool translatedHelp=true;
        for(int language=0;language<Localisation::numLanguages;++language){
            Localisation::setCurrent((Localisation::Language)language);
            for(const auto& entry:std::initializer_list<std::pair<juce::TextButton*,const char*>>{{&extractGroove,"Extract timing and accents from sample slices; apply to unlocked generated parts"},{&copyDetected,"Copy the estimated spectral note map to a new MIDI track. Analyse with NOTES first."}}){
                const auto translated=tr(entry.second);translatedHelp=translatedHelp&&entry.first->getTooltip()==translated&&(language==0||translated!=entry.second);
            }
        }
        Localisation::setCurrent(helpLanguage);tipsOk=tipsOk&&translatedHelp;
        folder.getChildFile("studio-translations.txt").replaceWithText(translatedHelp?"PASS groove and detected-note tooltips translate in all six languages, including changes while Studio is open":"FAIL Studio help translations");
        owner.select(1,owner.selectedSection);owner.trackInspector.refresh();detailsOk=detailsOk&&inspectorSampler&&!inspectorSampler->isVisible();showTab(1);detailsOk=detailsOk&&target.getNumItems()==(int)owner.project.tracks.size();const auto recordingTarget=owner.audio.startRecording(1,0);showTab(0);detailsOk=detailsOk&&recordingTarget.wasOk()&&track==1;stage("recording destination");if(owner.audio.isRecording())owner.audio.finishRecording();owner.audio.stop();owner.select(0,owner.selectedSection);showTab(0);
        const juce::Point<int> normalSize(getWidth(),getHeight());setSize(940,630);resized();bool layoutOk=samplerTab.getLocalBounds().contains(performance.getBounds())&&sampleKeyboard.getHeight()>50;for(auto& field:fields){bool contained=false;for(const auto& card:sampler.cards)contained=contained||(card.second.contains(field.slider->getBounds())&&card.second.contains(field.caption->getBounds()));layoutOk=layoutOk&&contained;}for(size_t i=0;i<samplerButtons.size();++i){auto* button=samplerButtons[i];layoutOk=layoutOk&&button->getWidth()>60&&button->getHeight()>=24&&(i<4?getLocalBounds():sampler.getLocalBounds()).contains(button->getBounds());}tabs.setCurrentTabIndex(1);resized();for(auto* control:std::initializer_list<juce::Component*>{&audioRecordSource,&audioRecordButton,&audioFinishButton,&audioUseButton,&bounceButton,&audioStatus})layoutOk=layoutOk&&record.getLocalBounds().contains(control->getBounds())&&control->getWidth()>60&&control->getHeight()>=24;tabs.setCurrentTabIndex(0);setSize(normalSize.x,normalSize.y);resized();
        for(auto& field:fields)instrumentOk=instrumentOk&&field.slider->getSliderStyle()==juce::Slider::RotaryHorizontalVerticalDrag&&sampler.getLocalBounds().contains(field.slider->getBounds())&&sampler.getLocalBounds().contains(field.caption->getBounds())&&!field.caption->getBounds().intersects(field.slider->getBounds());
        instrumentOk=instrumentOk&&sampler.cards.size()==5&&!sampleIdentity.getText().isEmpty()&&wave.getWidth()>sampler.getWidth()-24&&wave.getHeight()>=140;
        folder.getChildFile("studio-instrument-design.txt").replaceWithText(instrumentOk?"PASS one full-width waveform; wheel/pinch/fit preserve project and Undo; real file/browser drop; mode and Attack changes support Undo; five compact modules, labels below knobs, usable slice actions at minimum size":"FAIL instrument layout or navigation");ok=ok&&instrumentOk;
        folder.getChildFile("studio-sampler-controls.txt").replaceWithText(detailsOk&&tipsOk&&layoutOk?"PASS inspector sampler entry; sample-only target IDs; wheel/pinch anchor and pan; transient/equal auto slicing and playable keyboard; sounding-note display; default reset preserves file/MIDI and supports Undo; detached tooltips; compact layout":"FAIL sampler controls: actions="+juce::String((int)detailsOk)+" tips="+juce::String((int)tipsOk)+" layout="+juce::String((int)layoutOk)+" first="+firstFailure);ok=ok&&detailsOk&&tipsOk&&layoutOk;
        {
            owner.checkpoint();auto& setup=selected()->sampler;setup.mode=2;setup.start=0;setup.end=1;setup.transpose=0;setup.fine=0;setup.sync=false;setup.snap=false;setup.sliceSnapBeats=0;setup.sliceCount=1;setup.slices.fill(0);owner.changed(false);refresh();
            const auto before=*selected();bool gridOk=true;
            sliceGrid.setSelectedId(5,juce::sendNotificationSync); // 1/16 (quarter beat)
            gridOk=selected()->sampler.sliceSnapBeats==.25&&!selected()->sampler.snap;
            const auto beforeMarkers=selected()->sampler.sliceCount;wave.onMarker(.3137,false);
            const auto& settings=selected()->sampler;double added=-1;
            for(int i=0;i<settings.sliceCount;++i)if(std::find(before.sampler.slices.begin(),before.sampler.slices.begin()+beforeMarkers,settings.slices[(size_t)i])==before.sampler.slices.begin()+beforeMarkers)added=settings.slices[(size_t)i];
            const double speed=settings.sync?owner.project.settings.bpm/settings.sourceBpm:std::pow(2.,(settings.transpose+settings.fine*.01)/12.);
            const double beat=(added-settings.start)*wave.asset->seconds()/speed*owner.project.settings.bpm/60.;
            gridOk=gridOk&&added>=0&&std::abs(beat/.25-std::round(beat/.25))<1e-7;
            owner.undo(false);owner.undo(false);owner.waitForSampleImportForTests();refresh();
            gridOk=gridOk&&selected()->sampler==before.sampler&&selected()->clips==before.clips;
            sliceGrid.setSelectedId(1,juce::sendNotificationSync);wave.onMarker(.3137,false);
            bool precise=false;for(int i=0;i<selected()->sampler.sliceCount;++i)precise=precise||selected()->sampler.slices[(size_t)i]==.3137;
            owner.undo(false);owner.undo(false);owner.waitForSampleImportForTests();refresh();
            owner.undo(false);owner.waitForSampleImportForTests();refresh();
            folder.getChildFile("studio-musical-grid.txt").replaceWithText(gridOk&&precise?"PASS actual musical grid, manual snap-off, MIDI preservation and Undo":"FAIL musical slice grid controls");ok=ok&&gridOk&&precise;
        }
        const auto wheelProject=juce::JSON::toString(projectJson(owner.project),false,17);const auto wheelUndos=owner.undoStack.size();bool wheelSafe=true;
        auto wheelOver=[&](juce::Component& component){const auto now=juce::Time::getCurrentTime();const auto centre=component.getLocalBounds().getCentre().toFloat();juce::MouseEvent e(mouse,centre,{},1,0,0,0,0,&component,&component,now,centre,now,1,false);juce::MouseWheelDetails gesture{};gesture.deltaY=1;component.mouseWheelMove(e,gesture);};
        for(auto& field:fields)wheelOver(*field.slider);
        for(auto* menu:{&target,&sampleMode,&sliceMethod,&sliceGrid,&sliceBank,&device,&sampleInput,&countIn,&quantise}){const int choice=menu->getSelectedId();wheelOver(*menu);wheelSafe=wheelSafe&&choice==menu->getSelectedId();}
        wheelSafe=wheelSafe&&wheelProject==juce::JSON::toString(projectJson(owner.project),false,17)&&wheelUndos==owner.undoStack.size();samplerPort.setViewPosition(0,0);
        folder.getChildFile("studio-scroll-meter.txt").replaceWithText(wheelSafe?"PASS Studio scrolling preserves sample parameters, track selection and Undo; bus meter checks moved to Mixer":"FAIL Studio scrolling");ok=ok&&wheelSafe;
        auto snapshot=[&](int tab,const char* name){showTab(tab);resized();auto image=createComponentSnapshot(getLocalBounds());auto out=folder.getChildFile(name).createOutputStream();return out&&juce::PNGImageFormat().writeImageToStream(image,*out);};
        owner.audio.liveMidi(0,juce::MidiMessage::noteOn(1,37,.8f));owner.audio.audioDeviceIOCallbackWithContext(nullptr,0,input.getArrayOfWritePointers(),2,512,context);updateNotes();
        sliceMethod.setSelectedId(2,juce::dontSendNotification);samplerButtons[4]->onClick();
        ok=snapshot(0,"studio-instrument.png")&&snapshot(0,"studio-sampler.png")&&snapshot(1,"studio-recording.png")&&snapshot(2,"studio-media.png")&&ok;
        owner.audio.stop();owner.dirty=false;const auto takeUndo=owner.undoStack.size();bool recorded=owner.audio.startRecording(0,0).wasOk();owner.audio.liveMidi(0,juce::MidiMessage::noteOn(1,37,.8f));for(int n=0;n<20;++n)owner.audio.audioDeviceIOCallbackWithContext(nullptr,0,input.getArrayOfWritePointers(),2,512,context);owner.audio.liveMidi(0,juce::MidiMessage::noteOff(1,37));owner.audio.audioDeviceIOCallbackWithContext(nullptr,0,input.getArrayOfWritePointers(),2,512,context);owner.studioWindow->closeButtonPressed();recorded=recorded&&!owner.audio.isRecording()&&owner.dirty&&owner.undoStack.size()==takeUndo+1&&std::any_of(owner.project.tracks[0].clips[0].notes.begin(),owner.project.tracks[0].clips[0].notes.end(),[](const Note& note){return note.pitch==37;});owner.audio.stop();owner.dirty=false;recorded=owner.audio.startRecording(0,0).wasOk()&&recorded;bool closing=false;owner.completeCloseChoice(0,[&]{closing=true;});recorded=!closing&&owner.audio.isRecording()&&recorded;owner.completeCloseChoice(2,[&]{closing=true;});recorded=closing&&!owner.audio.isRecording()&&recorded;if(owner.audio.isRecording())owner.audio.finishRecording();owner.audio.stop();ok=recorded&&ok;
        owner.loadSampleFile(4,file);owner.waitForSampleImportForTests();showTab(0);refresh();ok=target.getNumItems()==2&&target.getItemId(0)==1&&target.getItemId(1)==5&&ok;auto& drum=owner.project.tracks[4];drum.sampler.mode=2;drum.sampler.sliceCount=2;drum.sampler.slices[0]=0;drum.sampler.slices[1]=.5;drum.clips[0].notes={{0,.25,36,100,0},{.5,.25,37,100,0}};owner.changed(true,4);owner.select(4,0);owner.showEditor();owner.piano.fitNotes();owner.updateSizes();ok=!owner.piano.laneView()&&!owner.piano.ownerTrackIsDrum()&&drum.clips[0].notes[1].pitch==37&&ok;
        showTab(0);setTarget(4);refresh();const auto drumMidi=owner.project.tracks[4].clips;samplerButtons[3]->onClick();ok=owner.project.tracks[4].clips==drumMidi&&owner.project.tracks[4].sampler.mode==1&&ok;owner.undo(false);refresh();ok=owner.project.tracks[4].clips==drumMidi&&owner.project.tracks[4].sampler.mode==2&&ok;
        owner.audio.stop();bool audioErrorOk=true;if(owner.audio.devices.getCurrentAudioDevice()==nullptr){audioRecordSource.setSelectedId(1,juce::dontSendNotification);startAudioTake(folder.getChildFile("unavailable-input.wav"));audioErrorOk=!owner.audio.isAudioRecording()&&!audioRecordError.isEmpty()&&audioStatus.getText().contains(tr(audioRecordError));}audioRecordSource.setSelectedId(2,juce::dontSendNotification);const auto audioFile=folder.getChildFile("Studio-audio-take.wav");startAudioTake(audioFile);bool audioOk=audioErrorOk&&owner.audio.isAudioRecording()&&panelRecordingAudio;for(int n=0;n<10;++n)owner.audio.audioDeviceIOCallbackWithContext(nullptr,0,input.getArrayOfWritePointers(),2,512,context);tabs.setCurrentTabIndex(1);refreshAudioControls();resized();if(auto out=folder.getChildFile("studio-audio-recording.png").createOutputStream())audioOk=juce::PNGImageFormat().writeImageToStream(createComponentSnapshot(getLocalBounds()),*out)&&audioOk;else audioOk=false;audioFinishButton.onClick();refreshAudioControls();audioOk=audioOk&&lastTake.frames==5120&&audioUseButton.isEnabled()&&!owner.audio.isAudioRecording();const auto beforeAudioImport=owner.project;const auto audioUndo=owner.undoStack.size();audioUseButton.onClick();owner.waitForSampleImportForTests();audioOk=audioOk&&owner.project.tracks.size()==beforeAudioImport.tracks.size()+1&&owner.undoStack.size()==audioUndo+1&&owner.project.tracks.back().instrument=="sample"&&owner.project.tracks.back().mute;owner.undo(false);audioOk=audioOk&&owner.project.tracks.size()==beforeAudioImport.tracks.size()&&audioFile.existsAsFile();owner.audio.stop();folder.getChildFile("studio-audio-recording.txt").replaceWithText(audioOk?"PASS real master WAV capture, finish, import as muted sample track, one-step Undo and file retention":"FAIL audio take controls");ok=ok&&audioOk;
        {
            const int earlier=owner.project.addMidiTrack(),later=owner.project.addMidiTrack();bool identityOk=earlier>=0&&later>=0;
            if(identityOk){owner.loadSampleFile(later,file);owner.waitForSampleImportForTests();owner.select(later,0);setTarget(later);refresh();const auto identity=selected()->sessionId;const auto other=owner.project.tracks[0].sampler;
                owner.deleteMidiTrack(earlier);fields[0].slider->setValue(.22,juce::sendNotificationSync);
                identityOk=selected()&&track==later-1&&selected()->sessionId==identity&&std::abs(selected()->sampler.start-.22)<1.e-9&&owner.project.tracks[0].sampler==other;
                fields[0].slider->showTextBox();owner.deleteMidiTrack(later-1);const auto unchanged=juce::JSON::toString(projectJson(owner.project),false,17);const auto history=owner.undoStack.size();fields[0].slider->setValue(.33,juce::sendNotificationSync);
                identityOk=identityOk&&!selected()&&juce::JSON::toString(projectJson(owner.project),false,17)==unchanged&&owner.undoStack.size()==history;fields[0].slider->hideTextBox(true);
            }
            folder.getChildFile("studio-track-identity.txt").replaceWithText(identityOk?"PASS Studio follows a surviving track across compaction and ignores stale numeric edits after deletion":"FAIL Studio track identity/bounds");ok=identityOk&&ok;
        }
        {
            const auto unchanged=juce::JSON::toString(projectJson(owner.project),false,17);const auto targetFile=folder.getChildFile("cancelled-collection.fga");targetFile.deleteFile();
            runMedia(targetFile,true);const bool responsive=owner.isEnabled()&&owner.stopButton.isEnabled();task->cancel();
            const auto deadline=juce::Time::getMillisecondCounterHiRes()+10000;while(busy&&juce::Time::getMillisecondCounterHiRes()<deadline)juce::MessageManager::getInstance()->runDispatchLoopUntil(10);
            const bool committed=owner.projectFile==targetFile&&targetFile.existsAsFile();const bool unchangedOnCancel=juce::JSON::toString(projectJson(owner.project),false,17)==unchanged&&!targetFile.existsAsFile();
            const bool mediaOk=responsive&&!busy&&owner.isEnabled()&&isEnabled()&&(committed||unchangedOnCancel);
            folder.getChildFile("studio-media-cancel.txt").replaceWithText(mediaOk?"PASS media cancellation keeps transport responsive and either preserves the original or completes an already committed collection":"FAIL media cancellation/lifecycle");ok=mediaOk&&ok;owner.retiredJobs.retire(std::move(task));
        }
        owner.project=std::move(before);owner.projectFile=originalFile;owner.undoStack=std::move(undos);owner.redoStack=std::move(redos);owner.selectedTrack=selectedTrack;owner.dirty=wasDirty;owner.restoreInstruments();owner.waitForSampleImportForTests();owner.refreshControls();owner.showArrangement();setTarget(selectedTrack);refresh();
        folder.getChildFile("studio.txt").replaceWithText(ok?"PASS native Studio panels, sampler load, trim and undo":"FAIL Studio panels");return ok;
    }
    void endSession(){owner.audio.monitorSamplePitch(-1);owner.audio.stopSampleAudition();finish();finishAudioTake();releasePads();keys.allNotesOff(0);refreshAudioControls();}
    void refreshSampleState(){refresh();}
    int editedTrack(){return selected()?track:-1;}
    bool setControlForTests(const juce::String& caption,double value){for(auto& f:fields){const auto source=f.caption->getProperties()["labelSource"].toString();if(f.caption->getText()==caption||source==caption||f.caption->getText().equalsIgnoreCase(tr(caption))){f.slider->setValue(value,juce::sendNotificationSync);return true;}}return false;}
    void trimSilenceForTests(){trimSilence.triggerClick();juce::MessageManager::getInstance()->runDispatchLoopUntil(30);}
    void showTab(int n){owner.audio.stopSampleAudition();if(!owner.audio.isRecording())setTarget(std::clamp(owner.selectedTrack,0,(int)owner.project.tracks.size()-1));tabs.setCurrentTabIndex(std::clamp(n,0,2));resized();refresh();if(!owner.audio.isRecording())owner.audio.setMidiMonitor(track,monitor.getToggleState());}
    void paint(juce::Graphics& g)override{g.fillAll(StudioStyle::base);Daw::fillElevatedSurface(g,{0.f,0.f,(float)getWidth(),52.f},StudioStyle::surface);g.setColour(StudioStyle::line);g.drawHorizontalLine(51,0.f,(float)getWidth());}
    void resized()override{
        auto r=getLocalBounds().reduced(12);auto toolbar=r.removeFromTop(32);target.setBounds(toolbar.removeFromLeft(200));toolbar.removeFromLeft(8);for(int i=0;i<4;++i){samplerButtons[(size_t)i]->setBounds(toolbar.removeFromLeft(132).reduced(2,0));}importLimits.setBounds(toolbar.removeFromLeft(66).reduced(2,0));cancelImport.setBounds(toolbar.reduced(2,0));r.removeFromTop(8);tabs.setBounds(r);
        auto tab=samplerTab.getLocalBounds();const bool sliced=selected()!=nullptr&&selected()->sampler.mode==2&&selected()->sampler.sliceCount>0;
        const int padCount=sliced?std::min(16,std::max(0,selected()->sampler.sliceCount-std::max(0,sliceBank.getSelectedId()-1)*16)):0;const int padColumns=std::max(1,std::min(8,padCount)),padRows=(padCount+padColumns-1)/padColumns;
        performance.setBounds(tab.removeFromBottom(142+padRows*28).reduced(8,4));samplerPort.setBounds(tab);
        sampler.setSize(std::max(880,samplerPort.getWidth()-12),std::max(514,samplerPort.getHeight()));
        auto s=sampler.getLocalBounds().reduced(8);auto file=s.removeFromTop(20);sampleIdentity.setBounds(file.removeFromLeft(file.getWidth()/2));sampleDetails.setBounds(file);sampleDetails.setJustificationType(juce::Justification::centredRight);
        wave.setBounds(s.removeFromTop(s.getHeight()-334));s.removeFromTop(8);
        auto gridRow=s.removeFromTop(26);sliceGrid.setBounds(gridRow.removeFromLeft(160));
        auto sliceRow=s.removeFromTop(28);sampleMode.setBounds(sliceRow.removeFromLeft(88));sliceRow.removeFromLeft(4);sliceMethod.setBounds(sliceRow.removeFromLeft(110));sliceRow.removeFromLeft(4);samplerButtons[4]->setBounds(sliceRow.removeFromLeft(100));sliceRow.removeFromLeft(4);samplerButtons[5]->setBounds(sliceRow.removeFromLeft(112));sliceRow.removeFromLeft(8);const int flagWidth=sliceRow.getWidth()/5;for(auto* flag:flags)flag->setBounds(sliceRow.removeFromLeft(flagWidth));s.removeFromTop(8);
        auto topRow=s.removeFromTop(128);s.removeFromTop(8);auto bottomRow=s.removeFromTop(128);
        auto region=topRow.removeFromLeft((int)((topRow.getWidth()-8)*.6));topRow.removeFromLeft(8);auto tuning=bottomRow.removeFromLeft((int)((bottomRow.getWidth()-16)*.4));bottomRow.removeFromLeft(8);auto filter=bottomRow.removeFromLeft((int)((bottomRow.getWidth()-8)/3.));bottomRow.removeFromLeft(8);
        sampler.cards.clear();auto module=[&](const char* title,juce::Rectangle<int> card,std::initializer_list<int> indexes){
            sampler.cards.push_back({title,card});auto content=card.reduced(8);content.removeFromTop(20);const int cellWidth=content.getWidth()/(int)indexes.size();int column=0;
            for(int index:indexes){auto& field=fields[(size_t)index];auto cell=juce::Rectangle<int>(content.getX()+column++*cellWidth,content.getY(),cellWidth,84);field.slider->setBounds(cell.removeFromTop(64).reduced(2,0));field.slider->setTextBoxStyle(juce::Slider::TextBoxBelow,false,std::min(74,cellWidth-4),18);field.caption->setFont(StudioStyle::font(Daw::small));field.caption->setBounds(cell.reduced(1,0));}
        };
        module("REGION & LOOP",region,{0,1,2,3,4,5,6});module("AMPLITUDE ENVELOPE",topRow,{11,12,13,14,15});module("TUNING & PLAYBACK",tuning,{7,8,9,10,21});module("FILTER",filter,{16,17});module("SLICE & SYNC",bottomRow,{18,19,20});
        auto foot=performance.getLocalBounds();auto audition=foot.removeFromTop(28);samplePlay.setBounds(audition.removeFromLeft(128).reduced(0,1));audition.removeFromLeft(4);sampleStop.setBounds(audition.removeFromLeft(64).reduced(0,1));audition.removeFromLeft(4);sampleRepeat.setBounds(audition.removeFromLeft(144));noteMapButton.setBounds(audition.removeFromRight(64).reduced(2,0));samplePitch.setBounds(audition.reduced(4,0));auto grooveActions=foot.removeFromTop(26);extractGroove.setBounds(grooveActions.removeFromLeft(160).reduced(1,0));copyDetected.setBounds(grooveActions.removeFromLeft(160).reduced(1,0));trimSilence.setBounds(grooveActions.removeFromLeft(160).reduced(1,0));auto info=foot.removeFromTop(24);sampleNote.setBounds(info.removeFromRight(std::min(240,info.getWidth()/3)));sampleInput.setBounds(info.removeFromLeft(190).reduced(0,1));sampleMonitor.setBounds(info.removeFromLeft(112));sliceBank.setBounds(info.reduced(4,1));
        if(sliced){auto padsArea=foot.removeFromTop(padRows*28);for(int i=0;i<16;++i)pads[(size_t)i]->setBounds(padsArea.getX()+(i%padColumns)*padsArea.getWidth()/padColumns,padsArea.getY()+(i/padColumns)*28,padsArea.getWidth()/padColumns-4,24);}
        sampleKeyboard.setBounds(foot);sampler.repaint();
        auto rec=record.getLocalBounds().reduced(12);record.cards={{"MIDI RECORDING",rec.withHeight(226)},{"AUDIO RECORDING",rec.withTrimmedTop(238).withHeight(128)},{"PLAY & RECORD",rec.withTrimmedTop(378).withHeight(std::min(160,std::max(0,rec.getHeight()-378)))}};rec.reduce(12,8);rec.removeFromTop(28);
        auto inputRow=rec.removeFromTop(30);refreshInput.setBounds(inputRow.removeFromRight(110).reduced(2,0));device.setBounds(inputRow);rec.removeFromTop(12);auto rr=rec.removeFromTop(30);monitor.setBounds(rr.removeFromLeft(150));countIn.setBounds(rr.removeFromLeft(150));quantise.setBounds(rr.removeFromLeft(170));overdub.setBounds(rr.removeFromLeft(150));rec.removeFromTop(10);rr=rec.removeFromTop(36);recordButton.setBounds(rr.removeFromLeft(170));stopButton.setBounds(rr.removeFromLeft(100));offset.setBounds(rr.removeFromLeft(220));recordStatus.setBounds(rec.removeFromTop(52));keyboard.setBounds(record.cards[2].second.reduced(12,8).withTrimmedTop(28));auto ar=record.cards[1].second.reduced(12,8);ar.removeFromTop(24);auto row=ar.removeFromTop(30);audioRecordSource.setBounds(row.removeFromLeft(170).reduced(2,0));audioRecordButton.setBounds(row.removeFromLeft(132).reduced(2,0));audioFinishButton.setBounds(row.removeFromLeft(160).reduced(2,0));audioUseButton.setBounds(row.removeFromLeft(150).reduced(2,0));bounceButton.setBounds(row.removeFromLeft(150).reduced(2,0));audioStatus.setBounds(ar.reduced(2,4));
        auto mr=media.getLocalBounds().reduced(12);media.cards={{"PROJECT SAMPLES",mr.withHeight(268)}};mr.reduce(12,8);mr.removeFromTop(28);auto actions=mr.removeFromTop(36);for(auto* button:mediaButtons)button->setBounds(actions.removeFromLeft(std::min(270,actions.getWidth())).reduced(3,0));mr.removeFromTop(18);mediaInfo.setBounds(mr.removeFromTop(150));

    }
private:
    juce::StringArray trackNames;std::vector<int> trackIds;MainComponent& owner;std::uint64_t lastUiRevision=~std::uint64_t{0};bool lastBusy=false,lastRestricted=false;int track=-1;std::uint64_t trackSessionId=0;bool updating=false,lastImportActive=false;int lastTab=-1,lastKeyboardBase=-1,inputPoll=0;
    juce::ComboBox target,device,countIn,quantise,sliceBank,sliceMethod,sampleInput;std::array<juce::TextButton*,16> pads{};std::array<bool,16> padHeld{};std::array<int,16> padTracks{},padNotes{};
    StudioTabsTheme tabTheme;juce::TabbedComponent tabs;SamplerSurface sampler,record,media;juce::Component samplerTab,performance;juce::Viewport samplerPort;
    Waveform wave;juce::Slider offset;juce::ToggleButton sampleMonitor{"MIDI INPUT"},monitor{"MONITOR"},overdub{"OVERDUB"};
    static constexpr std::array<double,10> sliceGridBeats{{.125,1./6.,.25,1./3.,.5,1,2,4,8,16}};
    juce::ComboBox sampleMode,audioRecordSource,sliceGrid;
    juce::TextButton importLimits,cancelImport;
    juce::TextButton audioRecordButton,audioFinishButton,audioUseButton,bounceButton;
    juce::Label audioStatus;juce::String audioRecordError;AudioTake lastTake;bool lastTakeMaster=false,panelRecordingAudio=false;

    juce::TextButton samplePlay,sampleStop;juce::ToggleButton sampleRepeat;
    juce::TextButton recordButton{"RECORD"},stopButton{"STOP"},refreshInput{"REFRESH"};juce::Array<juce::MidiDeviceInfo> midiDevices;juce::Label recordStatus,mediaInfo,sampleNote,sampleIdentity,sampleDetails;PitchReadout samplePitch;std::unique_ptr<juce::TooltipWindow> tooltips;
    juce::MidiKeyboardState keys;StudioKeyboard keyboard,sampleKeyboard;bool busy=false;
    std::vector<std::unique_ptr<juce::Component>> controls;std::vector<juce::TextButton*> samplerButtons,mediaButtons;
    std::vector<juce::ToggleButton*> flags;std::vector<bool SamplerSettings::*> flagMembers;
    struct Field {juce::Label* caption;juce::Slider* slider;double SamplerSettings::*real=nullptr;int SamplerSettings::*integer=nullptr;bool root=false;};std::vector<Field> fields;
    SamplePitchStatistics pitchStats;int pitchMode=0;std::uint64_t pitchGeneration=0;
    juce::TextButton extractGroove{"EXTRACT GROOVE"},copyDetected{"NOTES TO MIDI"},trimSilence{"TRIM SILENCE"};SamplerSettings committedSampler;juce::TextButton noteMapButton{"NOTES"};std::shared_ptr<std::atomic<unsigned>> analysisEpoch=std::make_shared<std::atomic<unsigned>>(0);bool analysingNotes=false,noteMapReady=false,noteMapWanted=Localisation::setting("studio.noteMap","0")=="1",lastAudition=false;
    void toggleNoteMap(){
        noteMapWanted=!noteMapWanted;Localisation::setSetting("studio.noteMap",noteMapWanted?"1":"0");updateNoteMap();
    }
    void updateNoteMap(){
        wave.showNoteOverlay=noteMapWanted&&noteMapReady;noteMapButton.setToggleState(noteMapWanted,juce::dontSendNotification);wave.repaint();
        if(!wave.asset||!noteMapWanted||noteMapReady||analysingNotes)return;
        analysingNotes=true;noteMapButton.setButtonText("...");
        auto asset=wave.asset;auto epoch=analysisEpoch;const unsigned generation=++*epoch;juce::Component::SafePointer<Panel> safe(this);
        juce::Thread::launch([asset,epoch,generation,safe]{auto notes=analyseSampleNotes(*asset,epoch.get(),generation);if(epoch->load()!=generation)return;juce::MessageManager::callAsync([safe,epoch,generation,notes=std::move(notes)]()mutable{
            if(!safe||epoch->load()!=generation)return;safe->analysingNotes=false;safe->noteMapButton.setEnabled(true);safe->noteMapButton.setButtonText(tr("NOTES"));safe->wave.noteRegions=std::move(notes);safe->noteMapReady=true;safe->wave.showNoteOverlay=safe->noteMapWanted;safe->noteMapButton.setToggleState(safe->noteMapWanted,juce::dontSendNotification);safe->wave.repaint();if(safe->wave.noteRegions.empty())safe->owner.message("No stable notes found. The note map is an estimate, especially for drums and dense mixes.");});});
    }
    std::vector<CapturedMidi> pending;std::unique_ptr<juce::FileChooser> chooser;std::unique_ptr<MediaTask> task;
    void updateNotes(){if(!selected()){releasePads();sampler.setEnabled(false);return;}
        if(!selected()){sampleKeyboard.showNotes({});keyboard.showNotes({});return;}
        auto notes=tabs.getCurrentTabIndex()==0&&selected()->instrument!="sample"?std::array<bool,128>{}:owner.audio.activeNotes(track);const int auditionNote=owner.audio.sampleAuditionNote(track);if(auditionNote>=0)notes[(size_t)auditionNote]=true;sampleKeyboard.showNotes(notes);keyboard.showNotes(notes);if(wave.playing!=notes){wave.playing=notes;wave.repaint();}
        juce::StringArray names,details;int count=0;for(int n=0;n<128;++n)if(notes[(size_t)n]){++count;auto name=juce::MidiMessage::getMidiNoteName(n,true,true,3);if(names.size()<4)names.add(name);details.add(name+" · MIDI "+juce::String(n));}
        sampleNote.setText(names.isEmpty()?tr("No active notes"):tr("MIDI NOTE")+"  "+names.joinIntoString(" · ")+(count>4?" +"+juce::String(count-4):juce::String()),juce::dontSendNotification);
        if(owner.audio.midiInputOverflow())sampleNote.setText(tr("MIDI input events dropped")+" · "+sampleNote.getText(),juce::dontSendNotification);
        sampleNote.setTooltip(count?details.joinIntoString("\n"):tr("Notes currently sounding, including one-shot sample tails and MIDI playback."));
        const auto detected=owner.audio.samplePitch();
        if(detected.generation!=pitchGeneration){pitchStats={};pitchGeneration=detected.generation;}
        pitchStats.add(detected);
        // A valid cached reading can be the first UI reading after another consumer polled it.
        // Seed once; subsequent stale readings must never bias the average or histogram.
        if(pitchStats.weight==0&&detected.midi>=0){auto first=detected;first.fresh=true;pitchStats.add(first);}
        const auto pitch=pitchStats.reading(pitchMode);
        juce::String pitchText=tr(pitchMode==0?"LAST PITCH":pitchMode==1?"AVERAGE PITCH":"DOMINANT PITCH")+": ";
        if(pitch.midi>=0){const int cents=(int)std::lround(pitch.cents);pitchText+=juce::MidiMessage::getMidiNoteName(pitch.midi,true,true,3)+" "+(cents>=0?"+":"")+juce::String(cents)+" ct";
            if(pitchMode==0)pitchText+="  "+juce::String(pitch.hz,1)+" Hz";
            if(pitchMode==1&&pitchStats.dominant()>=0)pitchText+="  / "+tr("Dominant")+": "+juce::MidiMessage::getMidiNoteName(pitchStats.dominant(),true,true,3);
        }else pitchText+="-";
        samplePitch.setText(pitchText,juce::dontSendNotification);
        for(int i=0;i<16;++i){const int note=selected()->sampler.sliceBase+std::max(0,sliceBank.getSelectedId()-1)*16+i;pads[(size_t)i]->setToggleState(note<128&&notes[(size_t)note],juce::dontSendNotification);}
    }
    void sliceSample(bool checkpoint){
        if(!selected())return;const auto asset=owner.audio.sampleAsset(track);if(!asset)return;if(checkpoint)owner.checkpoint();releasePads();keys.allNotesOff(0);auto& settings=selected()->sampler;
        std::vector<double> points;const int limit=128-settings.sliceBase;
        if(sliceMethod.getSelectedId()<=1)points=detectSampleSlices(*asset,settings.start,settings.end,settings.sensitivity,limit);
        else{const int count=std::min(limit,1<<sliceMethod.getSelectedId());for(int i=0;i<count;++i)points.push_back(settings.start+(settings.end-settings.start)*i/count);}
        if(settings.sliceSnapBeats>0){for(auto& point:points)point=snapSlicePoint(*asset,point,settings,owner.project.settings.bpm);
            points.erase(std::remove_if(points.begin(),points.end(),[&](double point){return point>=settings.end-.000001;}),points.end());}
        settings.slices.fill(0);settings.sliceCount=(int)points.size();std::copy(points.begin(),points.end(),settings.slices.begin());settings.mode=2;sliceBank.setSelectedId(1,juce::dontSendNotification);commit();
    }
    void resetSample(){
        if(!selected()||!owner.audio.sampleAsset(track))return;owner.checkpoint();releasePads();keys.allNotesOff(0);owner.audio.liveMidi(track,juce::MidiMessage::allSoundOff(1),false);
        auto& target=*selected();target.sampler=target.vocalChops?vocalSamplerSettings():SamplerSettings{};if(!target.vocalChops){target.sampler.mode=isDrumTrack(track)?1:0;target.sampler.polyphony=8;}target.sampleRoot=isDrumTrack(track)?(target.engine.midiNote>=0?target.engine.midiNote:fgd::defaultNote(track-4)):60;
        wave.zoom=1;wave.scroll=0;sliceMethod.setSelectedId(1,juce::dontSendNotification);commit();
    }
    Track* selected(){
        if(trackSessionId==0&&juce::isPositiveAndBelow(track,(int)owner.project.tracks.size()))trackSessionId=owner.project.tracks[(size_t)track].sessionId;
        auto it=std::find_if(owner.project.tracks.begin(),owner.project.tracks.end(),[this](const Track& t){return t.sessionId==trackSessionId;});
        if(it==owner.project.tracks.end()){track=-1;return nullptr;}track=(int)std::distance(owner.project.tracks.begin(),it);return &*it;
    }
    void setTarget(int index){track=index;trackSessionId=juce::isPositiveAndBelow(track,(int)owner.project.tracks.size())?owner.project.tracks[(size_t)track].sessionId:0;}
    template<class T> T* control(juce::Component& page){auto p=std::make_unique<T>();auto* raw=p.get();page.addAndMakeVisible(raw);controls.push_back(std::move(p));return raw;}
    void button(juce::Component& page,juce::String title,std::function<void()> fn){auto* b=control<juce::TextButton>(page);Localisation::bindText(*b,title);b->onClick=[this,fn=std::move(fn)]{if(selected())fn();};Localisation::bindTip(*b,studioTip(title));(&page==&sampler?samplerButtons:mediaButtons).push_back(b);}
    void toggle(juce::Component& page,juce::String name,bool SamplerSettings::*member){auto* b=control<juce::ToggleButton>(page);Localisation::bindText(*b,name);b->onClick=[this,b,member]{if(updating||!selected())return;owner.checkpoint();selected()->sampler.*member=b->getToggleState();if(member==&SamplerSettings::snap)selected()->sampler.sliceSnapBeats=0;commit();};Localisation::bindTip(*b,studioTip(name));flags.push_back(b);flagMembers.push_back(member);}
    Field makeField(juce::String title,double lo,double hi,double step){Field f;f.caption=control<juce::Label>(sampler);Localisation::bindLabel(*f.caption,title);f.slider=control<juce::Slider>(sampler);f.slider->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);f.slider->setRotaryParameters(juce::MathConstants<float>::pi*1.25f,juce::MathConstants<float>::pi*2.75f,true);f.slider->setMouseDragSensitivity(220);f.slider->setTextBoxStyle(juce::Slider::TextBoxBelow,false,74,16);f.caption->setJustificationType(juce::Justification::centred);f.caption->setFont(StudioStyle::font(Daw::small));f.caption->setBorderSize(juce::BorderSize<int>(0));f.slider->setRange(lo,hi,step);f.slider->textFromValueFunction=[](double v){const int digits=std::abs(v)>=100?1:std::abs(v)>=10?2:3;return juce::String(v,digits);};f.slider->setColour(juce::Slider::textBoxTextColourId,StudioStyle::text);Localisation::bindTip(*f.slider,studioTip(title));Localisation::bindTip(*f.caption,studioTip(title));owner.trackGesture(*f.slider);return f;}
    void scalar(juce::String name,double SamplerSettings::*member,double lo,double hi,double step){auto f=makeField(name,lo,hi,step);f.real=member;auto* slider=f.slider;slider->onValueChange=[this,slider,member]{if(updating||!selected())return;owner.checkpointControl(*slider);selected()->sampler.*member=owner.valueFromControl(*slider);
        // An audio clip's SOURCE BPM is its tempo: changing it stretches the clip to the project tempo
        // straight away (Tempo Sync on), instead of waiting for TEMPO SYNC to be pressed.
        if(member==&SamplerSettings::sourceBpm&&std::any_of(selected()->clips.begin(),selected()->clips.end(),[](const Clip& c){return c.audioOffset>=0;}))selected()->sampler.sync=true;commit();};fields.push_back(f);}
    void integer(juce::String name,int SamplerSettings::*member,int lo,int hi){auto f=makeField(name,lo,hi,1);f.integer=member;f.root=!member;auto* slider=f.slider;slider->onValueChange=[this,slider,member]{if(updating||!selected())return;owner.checkpointControl(*slider);if(member)selected()->sampler.*member=(int)slider->getValue();else selected()->sampleRoot=(int)slider->getValue();commit();};fields.push_back(f);}
    void releasePads(){for(int i=0;i<16;++i)if(padHeld[(size_t)i]){padHeld[(size_t)i]=false;owner.audio.liveMidi(padTracks[(size_t)i],juce::MidiMessage::noteOff(1,padNotes[(size_t)i]));}}
    void commit(){if(!selected())return;selected()->sampler.normalise();owner.syncAudioRegions(track,committedSampler);remapVocalChops(owner.project,track,wave.settings);owner.changed(false);refresh();}
    void choose(juce::String title,juce::String filter,bool save,std::function<void(juce::File)> fn,bool directory=false){const auto identity=trackSessionId;chooser=std::make_unique<juce::FileChooser>(tr(title),juce::File(),filter,true,false,this);juce::Component::SafePointer<Panel> safe(this);chooser->launchAsync((save?juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::warnAboutOverwriting:juce::FileBrowserComponent::openMode)|(directory?juce::FileBrowserComponent::canSelectDirectories:juce::FileBrowserComponent::canSelectFiles),[safe,fn,identity,save,directory,filter](const juce::FileChooser& c){if(!safe||c.getResult()==juce::File())return;if(!safe->selected()||safe->trackSessionId!=identity){safe->owner.message(tr("The selected track changed. Choose a track and try again."),true);return;}fn(save?stampedFile(directory?c.getResult():withChosenExtension(c.getResult(),filter)):c.getResult());});}
    void refresh(){
        tabs.setTabName(0,tr("SAMPLER"));tabs.setTabName(1,Localisation::upper(tr("Recording")));tabs.setTabName(2,tr("MEDIA"));
        if(owner.project.tracks.empty())return;updating=true;
        if(!selected()){setTarget(std::clamp(owner.selectedTrack,0,(int)owner.project.tracks.size()-1));owner.audio.setMidiMonitor(track,monitor.getToggleState());}
        if(auto* current=selected())committedSampler=current->sampler;
        juce::StringArray names;std::vector<int> ids;const bool samplesOnly=tabs.getCurrentTabIndex()==0;
        for(size_t i=0;i<owner.project.tracks.size();++i)if(!samplesOnly||owner.project.tracks[i].instrument=="sample"){names.add(juce::String::fromUTF8(owner.project.tracks[i].name.c_str()));ids.push_back((int)i);}
        if(names!=trackNames||ids!=trackIds){trackNames=names;trackIds=ids;target.clear(juce::dontSendNotification);for(size_t i=0;i<ids.size();++i)target.addItem(names[(int)i],ids[i]+1);}
        if(samplesOnly&&!owner.audio.isRecording()&&!ids.empty()&&std::find(ids.begin(),ids.end(),track)==ids.end()){releasePads();keys.allNotesOff(0);setTarget(ids.front());owner.select(track,owner.selectedSection);owner.audio.setMidiMonitor(track,monitor.getToggleState());}
        if(samplesOnly&&!owner.audio.isRecording()&&ids.empty()){const int next=std::clamp(owner.selectedTrack,0,(int)owner.project.tracks.size()-1);if(next!=track){releasePads();keys.allNotesOff(0);setTarget(next);owner.audio.setMidiMonitor(track,monitor.getToggleState());}}
        target.setTextWhenNothingSelected(tr("No sample tracks"));target.setSelectedId(std::find(ids.begin(),ids.end(),track)!=ids.end()?track+1:0,juce::dontSendNotification);target.setEnabled(!ids.empty()&&!owner.audio.isRecording());
        auto& s=selected()->sampler;wave.projectBpm=owner.project.settings.bpm;
        int gridId=s.snap?2:1;for(size_t i=0;i<sliceGridBeats.size();++i)if(std::abs(s.sliceSnapBeats-sliceGridBeats[i])<1e-8)gridId=(int)i+3;
        sliceGrid.setSelectedId(gridId,juce::dontSendNotification);cancelImport.setEnabled(owner.sampleImportActive());
        for(int id=2;id<=6;++id)sliceMethod.setItemEnabled(id,(1<<id)<=128-s.sliceBase);if(sliceMethod.getSelectedId()>1&&(1<<sliceMethod.getSelectedId())>128-s.sliceBase)sliceMethod.setSelectedId(1,juce::dontSendNotification);auto asset=owner.audio.sampleAsset(track);if(asset!=wave.asset){++*analysisEpoch;analysingNotes=false;noteMapReady=false;wave.noteRegions.clear();wave.showNoteOverlay=false;noteMapButton.setToggleState(false,juce::dontSendNotification);noteMapButton.setEnabled(asset!=nullptr);noteMapButton.setButtonText(tr("NOTES"));owner.audio.monitorSamplePitch(-1);owner.audio.stopSampleAudition();releasePads();keys.allNotesOff(0);wave.zoom=1;wave.scroll=0;lastKeyboardBase=-1;}wave.asset=std::move(asset);const bool hasSample=wave.asset!=nullptr;noteMapButton.setEnabled(hasSample);updateNoteMap();owner.audio.monitorSamplePitch(hasSample&&tabs.getCurrentTabIndex()==0?track:-1);
        const bool audition=owner.audio.isSampleAuditioning();lastAudition=audition;samplePlay.setEnabled(hasSample&&!audition&&!owner.audio.isRecording()&&!owner.audio.isAudioRecording());sampleStop.setEnabled(audition);sampleRepeat.setEnabled(hasSample&&!owner.audio.isRecording());sampleMode.setEnabled(hasSample);for(auto* flag:flags)flag->setEnabled(hasSample);for(auto& field:fields)field.slider->setEnabled(hasSample);for(size_t i=0;i<samplerButtons.size();++i)samplerButtons[i]->setEnabled((i<2||hasSample)&&!owner.audio.isRecording()&&!owner.audio.isAudioRecording()&&!busy);wave.settings=s;
        sampleIdentity.setText(hasSample?wave.asset->file.getFileName():tr("NO SAMPLE"),juce::dontSendNotification);sampleIdentity.setColour(juce::Label::textColourId,hasSample?StudioStyle::text:StudioStyle::textDim);sampleIdentity.setTooltip(hasSample?wave.asset->file.getFullPathName():juce::String());sampleDetails.setText(hasSample?juce::String(wave.asset->seconds(),2)+" s / "+juce::String(wave.asset->rate/1000.,1)+" kHz / "+juce::String(wave.asset->audio.getNumChannels())+" ch":juce::String(),juce::dontSendNotification);const int modeId=(s.mode<0?(isDrumTrack(track)?1:0):s.mode)+1;wave.gate=modeId==1;wave.fadeOutActive=!(s.loop&&modeId==1);wave.repaint();sampleMode.setSelectedId(modeId,juce::dontSendNotification);
        for(size_t i=0;i<flags.size();++i)flags[i]->setToggleState(s.*flagMembers[i],juce::dontSendNotification);
        const bool automatedFilter=owner.audio.isPlaying()&&std::any_of(selected()->parameters.begin(),selected()->parameters.end(),[](const auto& lane){return lane.slot==-1&&(lane.index==4||lane.index==5)&&lane.curve.active();});
        for(auto& f:fields){const int parameter=f.real==&SamplerSettings::cutoff?4:f.real==&SamplerSettings::resonance?5:-1;
            if(parameter>=0)owner.updateParameterDisplay(*f.slider,s.*f.real,parameter,*selected(),parameter==4);
            else f.slider->setValue(f.real?s.*f.real:f.root?selected()->sampleRoot:s.*f.integer,juce::dontSendNotification);
            const bool loopControl=f.real==&SamplerSettings::loopStart||f.real==&SamplerSettings::loopEnd||f.real==&SamplerSettings::crossfade;f.slider->setEnabled(hasSample&&(!loopControl||(s.loop&&modeId==1))&&(!f.root||modeId!=3)&&(f.real!=&SamplerSettings::fadeOut||!(s.loop&&modeId==1))&&(f.real!=&SamplerSettings::release||modeId==1)&&(f.real!=&SamplerSettings::sensitivity||sliceMethod.getSelectedId()<=1)&&((f.real!=&SamplerSettings::cutoff&&f.real!=&SamplerSettings::resonance)||s.filter||automatedFilter));}
        if(owner.sampleImportActive())sampleDetails.setText(owner.sampleImportMessage(),juce::dontSendNotification);
        flags[1]->setEnabled(hasSample&&modeId==1);sampleKeyboard.setVisible(true);sampleKeyboard.setEnabled(hasSample&&(modeId!=3||s.sliceCount>0));sampleKeyboard.setAvailableRange(0,127);sampleKeyboard.setKeyWidth(30);sampleKeyboard.mappedRange(modeId==3?s.sliceBase:0,modeId==3?s.sliceBase+s.sliceCount-1:127,modeId==3);const int banks=std::max(1,(s.sliceCount+15)/16);if(sliceBank.getNumItems()!=banks){sliceBank.clear(juce::dontSendNotification);for(int b=0;b<banks;++b)sliceBank.addItem(juce::String(b*16+1)+" – "+juce::String(std::min(s.sliceCount,(b+1)*16)),b+1);sliceBank.setSelectedId(1,juce::dontSendNotification);}for(int b=0;b<banks;++b)sliceBank.changeItemText(b+1,juce::String(b*16+1)+" – "+juce::String(std::min(s.sliceCount,(b+1)*16)));sliceBank.setVisible(hasSample&&modeId==3);sliceBank.setEnabled(banks>1);for(int i=0;i<16;++i){int index=std::max(0,sliceBank.getSelectedId()-1)*16+i;auto* pad=pads[(size_t)i];pad->setVisible(hasSample&&modeId==3&&index<s.sliceCount);pad->setButtonText(juce::MidiMessage::getMidiNoteName(s.sliceBase+index,true,true,3)+" · "+juce::String(index+1));pad->setTooltip(tr("Play this slice. Its MIDI note is shown on the pad.")+" "+juce::String(index+1));pad->setEnabled(hasSample);}sampleMonitor.setToggleState(monitor.getToggleState(),juce::dontSendNotification);sampleMonitor.setEnabled(hasSample&&sampleInput.getSelectedId()>1);sampleInput.setEnabled(!owner.audio.isRecording());
        sliceMethod.setEnabled(hasSample);samplerButtons[5]->setEnabled(hasSample&&s.mode==2&&s.sliceCount>0&&!selected()->locked);
        const int base=modeId==3?s.sliceBase+std::max(0,sliceBank.getSelectedId()-1)*16:std::max(0,selected()->sampleRoot-12);if(base!=lastKeyboardBase){lastKeyboardBase=base;sampleKeyboard.setLowestVisibleKey(base);sampleKeyboard.clearKeyMappings();sampleKeyboard.setKeyPressBaseOctave(base/12);const char mapping[]{"awsedftgyhujkolp"};for(int i=0;i<16&&base+i<128;++i)sampleKeyboard.setKeyPressForNote(juce::KeyPress(mapping[i]),base%12+i);}
        updating=false;refreshAudioControls();resized();
    }
    void saveRecordingSettings(){Localisation::setSetting("studio.midiInput",owner.audio.midiInput());Localisation::setSetting("studio.countIn",countIn.getSelectedId());Localisation::setSetting("studio.quantise",quantise.getSelectedId());Localisation::setSetting("studio.overdub",overdub.getToggleState()?1:0);Localisation::setSetting("studio.monitor",monitor.getToggleState()?1:0);Localisation::setSetting("studio.offset",offset.getValue());}
    void restoreRecordingSettings(){countIn.setSelectedId(std::clamp(Localisation::setting("studio.countIn","2").getIntValue(),1,3));quantise.setSelectedId(std::clamp(Localisation::setting("studio.quantise","1").getIntValue(),1,5));overdub.setToggleState(Localisation::setting("studio.overdub","1")=="1",juce::dontSendNotification);monitor.setToggleState(Localisation::setting("studio.monitor","0")=="1",juce::dontSendNotification);offset.setValue(Localisation::setting("studio.offset","0").getDoubleValue());auto id=Localisation::setting("studio.midiInput");auto devices=juce::MidiInput::getAvailableDevices();for(int i=0;i<devices.size();++i)if(devices[i].identifier==id)device.setSelectedId(i+2);owner.audio.setMidiMonitor(track,monitor.getToggleState());}
    void refreshMidiInputs(){const auto current=owner.audio.midiInput();midiDevices=juce::MidiInput::getAvailableDevices();device.clear(juce::dontSendNotification);device.addItem(tr("On-screen keyboard"),1);int selected=1;for(int i=0;i<midiDevices.size();++i){device.addItem(midiDevices[i].name,i+2);if(midiDevices[i].identifier==current)selected=i+2;}device.setSelectedId(selected,juce::dontSendNotification);if(selected==1&&current.isNotEmpty())owner.audio.setMidiInput({});sampleInput.clear(juce::dontSendNotification);sampleInput.addItem(tr("On-screen keyboard"),1);for(int i=0;i<midiDevices.size();++i)sampleInput.addItem(midiDevices[i].name,i+2);sampleInput.setSelectedId(selected,juce::dontSendNotification);}
    void startAudioTake(juce::File file){if(owner.audio.isRecording()||owner.audio.isAudioRecording())return;const bool sourceMaster=audioRecordSource.getSelectedId()==2;auto result=owner.audio.startAudioRecording(file.withFileExtension("wav"),sourceMaster?AudioEngine::AudioSource::master:AudioEngine::AudioSource::input);if(result.failed()){audioRecordError=result.getErrorMessage();owner.message(audioRecordError,true);refreshAudioControls();return;}audioRecordError.clear();lastTakeMaster=sourceMaster;panelRecordingAudio=true;owner.audio.play(true);refreshAudioControls();}
    void finishAudioTake(){if(!panelRecordingAudio)return;lastTake=owner.audio.finishAudioRecording();panelRecordingAudio=false;if(lastTake.overflow||lastTake.rateChanged){audioRecordError="Audio take interrupted: check the WAV before using it.";owner.message(audioRecordError,true);}}
    void refreshAudioControls(){if(panelRecordingAudio&&owner.audio.audioRecordingFailed())finishAudioTake();const bool audioRecording=owner.audio.isAudioRecording();owner.updateEditingAvailability();sampler.setEnabled(!owner.audio.isRecording()&&!audioRecording&&!busy);audioRecordButton.setEnabled(!audioRecording&&!owner.audio.isRecording()&&!busy&&owner.audio.devices.getCurrentAudioDevice()!=nullptr);audioRecordButton.setTooltip(owner.audio.devices.getCurrentAudioDevice()==nullptr?tr("Select an audio device in Settings before recording."):tr("Choose a WAV destination and start audio recording. MIDI takes and audio takes are separate."));audioFinishButton.setEnabled(audioRecording);audioUseButton.setEnabled(!audioRecording&&fitsSampleMemory(lastTake.frames,lastTake.rate,2)&&lastTake.playableSeconds()>0&&lastTake.file.existsAsFile());bounceButton.setEnabled(!audioRecording&&!owner.audio.isRecording()&&!busy);audioRecordSource.setEnabled(!audioRecording);recordButton.setEnabled(!audioRecording&&!busy&&!owner.loadingPlugin&&selected()!=nullptr);audioStatus.setColour(juce::Label::textColourId,!audioRecordError.isEmpty()||owner.audio.latencyIsLimited()?StudioStyle::accent:StudioStyle::textDim);audioStatus.setText((audioRecordError.isEmpty()?juce::String():tr(audioRecordError)+"\n")+(audioRecording?tr("Recording audio")+" · "+juce::String(owner.audio.audioRecordingSeconds(),1)+" s":lastTake.frames>0?lastTake.file.getFileName()+" · "+juce::String(lastTake.seconds(),2)+" s":tr("Choose an audio source and WAV destination."))+" · "+tr("Latency compensation")+": "+juce::String(owner.audio.latencySamples())+" / "+juce::String(owner.audio.latencyCapacity())+" "+tr("samples")+(owner.audio.latencyIsLimited()?juce::String::fromUTF8(" · ")+tr("Latency limit exceeded"):juce::String()),juce::dontSendNotification);audioUseButton.setTooltip(lastTake.frames>0&&lastTake.playableSeconds()<=0?tr("WAV saved. Record beyond latency pre-roll before importing."):lastTake.frames>0&&!fitsSampleMemory(lastTake.frames,lastTake.rate,2)?tr("WAV saved. Sampler import is limited to 30 minutes and 512 MiB decoded."):tr("Add the finished WAV as a new sample track at the recorded position. Master takes start muted to avoid doubling the mix. Undo removes the track, keeping the WAV."));}
    void setupAudioRecording(){
        for(auto* component:std::initializer_list<juce::Component*>{&audioRecordSource,&audioRecordButton,&audioFinishButton,&audioUseButton,&bounceButton,&audioStatus})record.addAndMakeVisible(component);
        audioStatus.setFont(StudioStyle::font(12));audioStatus.setJustificationType(juce::Justification::centredLeft);
        const juce::StringArray sources{"Audio input","Master mix"};audioRecordSource.addItemList(sources,1);Localisation::bindItems(audioRecordSource,sources);audioRecordSource.setSelectedId(1,juce::dontSendNotification);audioRecordSource.setScrollWheelEnabled(false);audioRecordSource.onChange=[this]{audioRecordError.clear();refreshAudioControls();};
        Localisation::bindText(audioRecordButton,"RECORD AUDIO");Localisation::bindText(audioFinishButton,"FINISH TAKE");Localisation::bindText(audioUseButton,"USE AUDIO TAKE");Localisation::bindText(bounceButton,"BOUNCE TRACK");
        Localisation::bindTip(audioRecordSource,"Record the audio input or the audible master mix to a stereo WAV. Audio input opens only when recording starts.");
        Localisation::bindTip(audioRecordButton,"Choose a WAV destination and start audio recording. MIDI takes and audio takes are separate.");
        Localisation::bindTip(audioFinishButton,"Finish and flush the audio take to disk; the song keeps its position.");
        Localisation::bindTip(audioUseButton,"Add the finished WAV as a new sample track at the recorded position. Master takes start muted to avoid doubling the mix. Undo removes the track, keeping the WAV.");
        Localisation::bindTip(bounceButton,"Render the selected track and its effects to a WAV using the export engine and latency compensation.");
        audioRecordButton.onClick=[this]{choose("RECORD AUDIO","*.wav",true,[this](juce::File file){startAudioTake(file);});};
        audioFinishButton.onClick=[this]{finishAudioTake();};bounceButton.onClick=[this]{owner.exportFile(5,track);};
        audioUseButton.onClick=[this]{if(owner.audio.isRecording()||owner.audio.isAudioRecording()||busy)return;owner.importAudioTakeAsync(lastTake,lastTakeMaster);};
    }
    void setupRecording(){
        for(auto* c:std::initializer_list<juce::Component*>{&device,&refreshInput,&countIn,&quantise,&monitor,&overdub,&offset,&recordButton,&stopButton,&recordStatus,&keyboard})record.addAndMakeVisible(c);
        Localisation::bindTip(device,"Choose the MIDI device to monitor or record; no device is needed for the on-screen keyboard.");Localisation::bindTip(refreshInput,"Refresh the list of connected MIDI devices.");Localisation::bindTip(monitor,"Listen to the selected MIDI input through the target track.");Localisation::bindTip(countIn,"Wait zero, one or two bars before recording starts.");Localisation::bindTip(quantise,"Align recorded note starts to this grid, preserving their lengths.");Localisation::bindTip(overdub,"Add notes to existing MIDI. Turn off to replace notes in the recorded region.");Localisation::bindTip(recordButton,"Start recording MIDI into the target track; press again to finish one undoable take.");Localisation::bindTip(stopButton,"Finish the MIDI take and stop playback.");
        refreshMidiInputs();Localisation::bindText(refreshInput,"REFRESH");refreshInput.onClick=[this]{refreshMidiInputs();};
        device.onChange=[this]{int index=device.getSelectedId()-2;auto r=owner.audio.setMidiInput(index>=0&&index<midiDevices.size()?midiDevices[index].identifier:juce::String());if(r.failed())owner.message(r.getErrorMessage(),true);sampleInput.setSelectedId(device.getSelectedId(),juce::dontSendNotification);};
        countIn.addItemList({"No count-in","1 bar count-in","2 bars count-in"},1);countIn.setSelectedId(2);
        quantise.addItemList({"Quantise off","1/4 notes","1/8 notes","1/16 notes","1/32 notes"},1);quantise.setSelectedId(1);overdub.setToggleState(true,juce::dontSendNotification);
        monitor.onClick=[this]{owner.audio.setMidiMonitor(track,monitor.getToggleState());};offset.setRange(-200,200,1);offset.setTextValueSuffix(" ms");Localisation::bindTip(offset,"Recording latency correction");offset.onValueChange=[this]{owner.audio.setRecordOffset(offset.getValue());};
        recordButton.setColour(juce::TextButton::buttonColourId,StudioStyle::meterHigh.darker(.6f));recordButton.onClick=[this]{if(owner.audio.isRecording()){finish();return;}if(!selected()||selected()->locked){owner.message(tr("Unlock the track before recording"),true);return;}pending.clear();auto r=owner.audio.startRecording(track,countIn.getSelectedId()-1);if(r.failed())owner.message(r.getErrorMessage(),true);};stopButton.onClick=[this]{finish();owner.audio.stop();};
    }
    void finish(){if(!owner.audio.isRecording())return;auto take=owner.audio.finishRecording();pending.insert(pending.end(),take.events.begin(),take.events.end());take.events=std::move(pending);pending.clear();const double grids[]{0,1,.5,.25,.125};assembleMidiTake(take,grids[std::clamp(quantise.getSelectedId()-1,0,4)]);auto next=owner.project;if(applyMidiTake(next,take,overdub.getToggleState())){owner.checkpoint();owner.project=std::move(next);owner.changed(true,take.track);}if(take.overflow)owner.message("MIDI input overflow: check the recorded take",true);}
    void handleNoteOn(juce::MidiKeyboardState*,int ch,int note,float velocity)override{if(!selected())return;owner.audio.stopSampleAudition();owner.audio.liveMidi(track,juce::MidiMessage::noteOn(ch,note,velocity));}
    void handleNoteOff(juce::MidiKeyboardState*,int ch,int note,float velocity)override{owner.audio.liveMidi(track,juce::MidiMessage::noteOff(ch,note,velocity));}
    void runMedia(juce::File file,bool collect){if(owner.audio.isRecording()||owner.audio.isAudioRecording()||owner.loadingPlugin)return;owner.audio.capturePluginStates(owner.project);task=std::make_unique<MediaTask>(owner.project,file,collect);juce::Component::SafePointer<Panel> safe(this);++owner.loadingPlugin;busy=true;owner.mediaBusy=true;owner.updateEditingAvailability();setEnabled(false);task->done=[safe,file,collect](juce::Result r,Project p,RelinkResult found){if(!safe)return;auto& o=safe->owner;--o.loadingPlugin;safe->busy=false;safe->setEnabled(true);o.mediaBusy=false;o.updateEditingAvailability();if(r.failed()){o.message(r.getErrorMessage(),true);return;}o.checkpoint();o.project=std::move(p);if(collect){o.projectFile=file;o.dirty=false;if(o.recoveryArmed)clearRecoverySnapshots(recoveryDirectory());}else o.dirty=true;o.restoreInstruments();o.refreshControls();o.message(collect?tr("Project and samples collected"):tr("Relinked: {found}; missing: {missing}").replace("{found}",juce::String(found.found)).replace("{missing}",juce::String(found.missing.size()))+(found.unverified.isEmpty()?juce::String():"; "+tr("Matched by name; content not verified:")+" "+juce::String(found.unverified.size())));};task->launchThread();}
    void timerCallback()override{const bool importing=owner.sampleImportActive();
        cancelImport.setEnabled(importing);if(importing)sampleDetails.setText(owner.sampleImportMessage(),juce::dontSendNotification);else if(lastImportActive)refresh();lastImportActive=importing;
        if(!isShowing()&&!owner.audio.isRecording()&&!owner.audio.isAudioRecording())return;
        if(++inputPoll>=15&&!owner.audio.isRecording()){inputPoll=0;const auto available=juce::MidiInput::getAvailableDevices();bool changed=available.size()!=midiDevices.size();if(!changed)for(int i=0;i<available.size();++i)if(available[i].identifier!=midiDevices[i].identifier||available[i].name!=midiDevices[i].name){changed=true;break;}if(changed)refreshMidiInputs();}
        if((tooltips!=nullptr)!=Localisation::tipsEnabled()){if(Localisation::tipsEnabled())tooltips=std::make_unique<juce::TooltipWindow>(this,500);else tooltips.reset();}refreshAudioControls();const bool audioRecording=owner.audio.isAudioRecording();updateNotes();if(lastTab!=tabs.getCurrentTabIndex()){owner.audio.stopSampleAudition();lastTab=tabs.getCurrentTabIndex();refresh();}if(owner.audio.isRecording()){owner.audio.drainRecorded(pending);if(!owner.audio.isPlaying()||owner.audio.recordingOverflow())finish();}bool recording=owner.audio.isRecording();if(recording||busy)for(int i=0;i<4;++i)samplerButtons[(size_t)i]->setEnabled(false);target.setEnabled(!recording&&!audioRecording&&target.getNumItems()>0);countIn.setEnabled(!recording);quantise.setEnabled(!recording);overdub.setEnabled(!recording);device.setEnabled(!recording);refreshInput.setEnabled(!recording);recordButton.setButtonText(tr(recording?"FINISH TAKE":"RECORD"));recordStatus.setText(owner.audio.midiInputOverflow()?tr("MIDI input events dropped"):recording?tr("Recording")+" · "+tr("Count-in")+": "+juce::String(owner.audio.countInRemaining(),1):tr("Notes, velocity and sustain are recorded. Quantisation preserves note lengths."),juce::dontSendNotification);if(!juce::ModifierKeys::getCurrentModifiersRealtime().isAnyMouseButtonDown()&&!recording&&!dynamic_cast<juce::TextEditor*>(juce::Component::getCurrentlyFocusedComponent()))if(lastAudition!=owner.audio.isSampleAuditioning()||lastUiRevision!=owner.controlRevision()||lastBusy!=owner.pluginsBusy()||lastRestricted!=owner.editingRestricted()){lastAudition=owner.audio.isSampleAuditioning();lastUiRevision=owner.controlRevision();lastBusy=owner.pluginsBusy();lastRestricted=owner.editingRestricted();refresh();}}
};
StudioWindow::StudioWindow(MainComponent& m):DocumentWindow("FASE GROOVE - STUDIO",StudioStyle::base,juce::DocumentWindow::closeButton),owner(m){setLookAndFeel(&m.theme);setUsingNativeTitleBar(true);panel=new Panel(m);setContentOwned(panel,true);setResizable(true,true);setResizeLimits(940,660,8192,8192);resetDefaultSize();setAlwaysOnTop(true);addAndMakeVisible(&dismissButton);dismissButton.setTooltip(tr("CLOSE"));dismissButton.onClick=[this]{closeButtonPressed();};resized();}
void StudioWindow::resized(){juce::DocumentWindow::resized();dismissButton.setBounds(getWidth()-46,12,28,28);dismissButton.toFront(false);}
StudioWindow::~StudioWindow(){clearContentComponent();setLookAndFeel(nullptr);}
void StudioWindow::refreshSampleState(){panel->refreshSampleState();}
int StudioWindow::editedTrack(){return panel->editedTrack();}
bool StudioWindow::setControlForTests(const juce::String& caption,double value){return panel->setControlForTests(caption,value);}
void StudioWindow::trimSilenceForTests(){panel->trimSilenceForTests();}
void StudioWindow::finishRecording(){panel->endSession();}
void StudioWindow::closeButtonPressed(){panel->endSession();owner.dismissAuxiliaryWindow(*this);}
bool StudioWindow::verify(const juce::File& folder){bool ok=panel->verify(folder);const juce::Point<int> standard(getWidth(),getHeight());setSize(standard.x+160,standard.y+100);ok=getWidth()==standard.x+160&&ok;setTopLeftPosition(7,9);dismissButton.onClick();ok=!isVisible()&&getName()=="FASE GROOVE - STUDIO"&&ok;open(0);ok=getWidth()==standard.x&&getHeight()==standard.y&&isAlwaysOnTop()&&isVisible()&&getPosition()!=juce::Point<int>(7,9)&&ok;folder.getChildFile("studio.txt").replaceWithText(ok?"PASS native Studio panels, sample load/trim/undo, MIDI routing and take recovery on close, drum slice pitches/editor, always-on-top and centred reopening":"FAIL Studio integration");return ok;}
void StudioWindow::resetDefaultSize(){const auto* display=juce::Desktop::getInstance().getDisplays().getPrimaryDisplay();setSize(display?std::clamp(display->userArea.getWidth()-48,940,1100):1100,display?std::clamp(display->userArea.getHeight()-48,660,780):780);}
void StudioWindow::open(int tab){panel->showTab(tab);if(!isVisible()){resetDefaultSize();centreWithSize(getWidth(),getHeight());}setAlwaysOnTop(true);setVisible(true);toFront(true);}
}
