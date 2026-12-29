// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "RetiredJobs.h"
#include "FileStamp.h"
#include "SongJob.h"
#include "SampleImport.h"
#include "AudioEngine.h"
#include "AudioReference.h"
#include "ProjectIO.h"
#include "core/SongChoice.h"
#include "StudioIO.h"
#include "DawTheme.h"
#include "InstrumentPanel.h"
#include "FamilyOptions.h"
#include "FamilyControls.h"
#include "LoadingView.h"
#include "Updater.h"
#include "DawWorkspace.h"
#include "PluginSettings.h"
#include "PluginBrowser.h"
#include "SampleBrowser.h"
#include "StudioWindow.h"
#include "MixerRoutingWindow.h"
#include "GraphicEqWindow.h"
#include <set>
#include <deque>
namespace fga {
class MainComponent;
class MixAssistantWindow;
class MasteringAssistantWindow;
class RenderProgressTask;
class ProjectAssistantPanel;
struct AssistantAudio;struct AssistantChange;
// A light, compact dismiss target in the inspector header, sharing the DAW palette.
class InspectorDismissButton final : public IconButton {
public:
    InspectorDismissButton():IconButton(Icon::close){}
    void paintButton(juce::Graphics& g,bool over,bool down)override{
        const auto centre=getLocalBounds().toFloat().getCentre();
        if(over||down||hasKeyboardFocus(true)){g.setColour(Daw::textDim.withAlpha(down?.22f:.12f));g.fillEllipse(centre.x-10,centre.y-10,20,20);}
        g.setColour(over?Daw::text:Daw::textDim);juce::Path mark;
        mark.startNewSubPath(centre.x-3.2f,centre.y-3.2f);mark.lineTo(centre.x+3.2f,centre.y+3.2f);
        mark.startNewSubPath(centre.x+3.2f,centre.y-3.2f);mark.lineTo(centre.x-3.2f,centre.y+3.2f);
        g.strokePath(mark,juce::PathStrokeType(1.3f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    }
};
bool verifyPianoTools(MainComponent&,const juce::File&);

// The narrow half of the GENERATE split button: it opens the scope menu (song, track,
// section, clip) so the four generation scopes share one slot instead of four buttons.
class GenerateMenuButton : public juce::Button {
public:
    GenerateMenuButton():juce::Button("generate-scope"){setWantsKeyboardFocus(false);setMouseCursor(juce::MouseCursor::PointingHandCursor);}
    void paintButton(juce::Graphics& g,bool over,bool down)override{
        const auto r=getLocalBounds().toFloat().reduced(.5f);
        // Same disabled fade as the labelled action next to it: during a take the whole
        // generation block dims together instead of leaving an active-looking caret.
        g.beginTransparencyLayer(isEnabled()?1.f:.38f);
        // Hardware key with the amber rim of the primary action it belongs to.
        Daw::KeyLook k;k.hover=over&&isEnabled();k.down=down;k.primary=true;Daw::drawKey(g,r,k,5.f);
        const float cx=r.getCentreX(),cy=r.getCentreY()+(down?1.f:.5f);juce::Path caret;
        caret.startNewSubPath(cx-3.5f,cy-1.5f);caret.lineTo(cx,cy+2.f);caret.lineTo(cx+3.5f,cy-1.5f);
        g.setColour(Daw::accent);g.strokePath(caret,juce::PathStrokeType(1.6f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
        g.endTransparencyLayer();
    }
};
// Deepest timeline zoom (pixels per bar): a 1/32 step, the finest SNAP grid, is 16 px wide.
constexpr double maxArrangementZoom=512;
class ArrangementView : public juce::Component, public juce::SettableTooltipClient {
public:
    explicit ArrangementView(MainComponent&);
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&,const juce::MouseWheelDetails&) override;
    bool verifyAutomation(const juce::File&);
    bool keyPressed(const juce::KeyPress&) override;
    // A track with nothing on the timeline (no clip with notes or audio) folds to a slim row until it is selected.
    int rowHeight(int row) const {const int ti=trackAtRow(row);return emptyTrack(ti)?emptyRowHeight:trackHeights[(size_t)ti];}
    static constexpr int emptyRowHeight=26;bool foldEmptyTracks=true;
    bool emptyTrack(int track) const;
    int rowY(int row) const;
    int rowAt(int y) const;
    int totalHeight() const;
    std::array<bool,maxTracks> volumeVisible{};
    // What each track's automation lane shows and edits: 0 volume, 1 pan, 2 master volume,
    // 3 + k the track's plugin parameter lane k.
    enum LaneTarget { laneVolume=0, lanePan, laneMaster, laneTempo, lanePlugin };
    std::array<int,maxTracks> laneTarget{};
    // Rack automation shares the existing timeline editor, like master volume.
    // Session identity prevents a new project or removed rack from redirecting an edit.
    std::array<std::uint64_t,maxTracks> laneRackSession{};
    int automationRack(int anchor)const;
    VolumeAutomation& envelope(int track) const;
    void makeEnvelopeManual(int track);
    double envelopeMax(int track) const;       // 2 for a gain, 1 for pan and plugin parameters
    double envelopeDefault(int track) const;   // a new lane's flat value
    juce::String envelopeTitle(int track) const;
    juce::String envelopeValueText(int track,double value)const;
    void showLaneTargetMenu(int track);
    double pixelsPerBar=6;
    std::set<ClipId> selectedClips;
    int fadeTrack=-1,fadeClip=-1,fadeSide=0;bool fadeMoved=false;
    int dropTrack=-1; // a sample dragged from the browser over this track
    double snapBeat(double beat,bool shift=false) const;   // shift: the opposite of SNAP for this drag
    double gridStep(bool shift) const;                      // 0 = free
    double gridBeats() const;   // the active snap step in beats (Auto follows the zoom), 0 when snap is off
private:
    friend class MainComponent;
    MainComponent& owner;
    std::array<int,maxTracks> trackHeights{};
    std::array<std::array<float,2>,maxTracks> headerHold{};
    std::array<int,maxTracks> headerHoldTick{};
    int heightTrack=-1,heightBefore=40;
    int hoverTrack=-1,hoverClip=-1;   // the clip under the pointer, outlined
    void setHover(int track,int clip);
    float heightAnchorY=0;
    int heightEdgeAt(const juce::MouseEvent&) const;
    void saveTrackHeights();
    int dragTrack=-1,dragPoint=-1;
    bool bending=false,loopDragging=false,copyingClip=false;
    double loopAnchor=0;
    // Loop brace gestures on the lower ruler: move an edge, move the region or draw a new one.
    enum LoopGesture { loopNone=0,loopLeftEdge,loopRightEdge,loopMove,loopDraw };
    int loopGesture=loopNone;bool loopGestureActive=false,loopWasOn=false;float loopPressX=0;double loopPressBeat=0,loopFrom=0,loopTo=0;
    int loopEdgeAt(float x) const;   // loopLeftEdge, loopRightEdge or loopNone
    void dragLoop(const juce::MouseEvent&);
public:
    bool verifyLoopEditing();
private:
    int clipTrack=-1,clipSource=-1,clipTarget=-1;
    double clipAnchorX=0,clipDropBeat=0,clipLiveBeat=0;float clipLiveY=0,clipAnchorY=0;
    // Live drag: the moving clips are captured once, then follow the mouse continuously;
    // the snapped landing place is outlined. Only the changed region is repainted.
    struct DragImage{juce::Image image;juce::Rectangle<int> source;int track=0,index=0;};std::vector<DragImage> dragImages;juce::Rectangle<int> dragDirty;
    void captureDragImages();juce::Rectangle<int> dragBounds()const;
    bool clipMoving=false;
    bool panning=false;
    juce::Point<int> panStart;
    juce::Point<float> panAnchor;
    int sectionAt(float x) const;
    int clipAt(int track,float x) const;
    int edgeAt(int track,float x) const;
    void beginResize(int section,int track,const juce::MouseEvent&);
    void cancelResize();
    int resizeSectionIndex=-1,resizeTrack=-1;
    float resizeAnchorX=0;
    double resizeOriginalLength=0,resizeLastLength=0,resizeOriginalStart=0;bool resizeFront=false;
    int frontEdgeAt(int track,float x) const;   // a free-timeline clip's left edge under x
    std::unique_ptr<Project> resizeBefore;
    double originalCurve=0;
    float dragY=0;
    int pointAt(int track,juce::Point<float>) const;
    float volumeY(int track,double value) const;
    void editPoint(juce::Point<float>,bool snap);

};
class PianoRoll : public juce::Component,public juce::SettableTooltipClient,private juce::Timer {
public:
    explicit PianoRoll(MainComponent&);
    void resized()override;
    juce::ComboBox ghostTrack,expressionLane;int ghost=-1,expressionMode=0;
    ~PianoRoll()override;
    void visibilityChanged()override;
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&,const juce::MouseWheelDetails&) override;
    bool keyPressed(const juce::KeyPress&) override;
    void clearSelection(){selected.clear();}
    bool guitarNotes=false;
    bool showScaleGuide=false,showActiveNotes=true;
    void setActiveNotesVisible(bool);
    std::vector<Note> ghostNotes()const;
    int lowNote=48,highNote=72,brushVelocity=100;
    bool flamBrush=false;
    int tool=1;
    bool selecting=false;
    juce::Rectangle<float> marquee;
    void fitNotes();
    bool verifyEditing();
    float rowHeight()const{return laneView()?40.f:std::max(5.f,(getHeight()-148.f)/(highNote-lowNote+1));}
    int leftMargin()const{return laneView()?148:64;}
    float velocityTop()const{return ownerTrackIsDrum()?112.f:(float)getHeight()-96;}
    float velocityHeight()const{return (float)getHeight()-velocityTop()-18;}
    bool ownerTrackIsDrum()const;
    void editVelocity(juce::Point<float>);
    void eraseAt(juce::Point<float>);
    bool laneView() const;
    bool scaleGuideAvailable() const;
    bool noteInScale(int midiNote,double relativeBeat=0) const;
    float noteY(const Note&) const;
    float noteHeight() const;
    float noteWidth(const Note&) const;
    int laneAt(float) const;
    double grid=.25,pixelsPerBeat=76;
    std::set<int> selected;
    void deleteSelected();
    bool editKeys(const juce::KeyPress&);
    void pasteNotes();
private:
    friend class MainComponent;
    MainComponent& owner;
    std::vector<Note> before;
    std::vector<Note> gestureOriginal;
    int previewTrack=-1;std::vector<int> previewPitches;
    void previewSelection();
    void finishGesture();
    void stopPreview();
    void timerCallback()override{stopPreview();}
    juce::Point<float> anchor;
    bool resizing=false,velocityDrag=false,editingVelocity=false,velocityCheckpoint=false,erasing=false,eraseCheckpoint=false;
    int hit(juce::Point<float>) const;
    void retainSelection(const std::vector<Note>&);
    double beat(float x) const {return std::max(0.,(x-leftMargin())/pixelsPerBeat);}
    int pitch(float y) const;
};
class AiComposerWindow;
class MainComponent : public juce::Component,private juce::Timer,public juce::FileDragAndDropTarget,public juce::DragAndDropContainer,public juce::DragAndDropTarget {
public:
    MainComponent();
    std::uint64_t controlRevision()const{return uiRevision;}
    ~MainComponent() override;
    // Opens the first .fga in a command line (double-click, file association, second instance).
    bool openFromCommandLine(const juce::String& commandLine);
    static juce::File projectInCommandLine(const juce::String& commandLine);
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    bool keyPressed(const juce::KeyPress&) override;
    bool isInterestedInFileDrag(const juce::StringArray&) override;
    void filesDropped(const juce::StringArray&,int,int) override;
    // Samples dragged from the browser onto a track.
    bool isInterestedInDragSource(const SourceDetails&) override;
    void itemDragMove(const SourceDetails&) override;
    void itemDragExit(const SourceDetails&) override;
    void itemDropped(const SourceDetails&) override;
    void showSampleBrowser(bool);
    void openGraphicEq(int track=-1);
    void refreshGraphicEq();
    bool verifySampleBrowser(const juce::File&);
    std::function<void(float)> onScaleChosen;
    Project project;
    int selectedTrack=0,selectedSection=0,selectedClip=-1;
    AudioEngine audio;
    RetiredJobs retiredJobs;
    PluginCatalog pluginCatalog;
    bool editingRestricted()const;
    void updateEditingAvailability();
    void stopPlaybackAndRecording();
    void checkpoint();
    void checkpointMix(const void* control=nullptr);
    // onlyTrack: just that track's notes changed (its schedule alone is rebuilt).
    void changed(bool schedule=true,int onlyTrack=-1);
    void mixChanged();
    void refreshKickLock();
    void select(int track,int section);
    void message(const juce::String&,bool error=false);
    std::vector<int> selectedNoteIndices()const{return std::vector<int>(piano.selected.begin(),piano.selected.end());}
    juce::String effectPath(int track,int slot,juce::Colour& colour)const;   // "PIANO → INSERT 2 → COMPRESSOR"
    void showTrackMenu(int);
    void showAddTrackMenu();
    void addMidiTrack(bool vocal=false);
    void addPartTrack(int part);   // SUB BASS (1) or COUNTER MELODY (2): an added track the arranger writes
    bool verifySampleImport(const juce::File&);
    void deleteMidiTrack(int);
    void showAddSectionMenu();
    void showVocalPhraseMenu();
    bool vocalTrackSelected()const;
    void arrangeFromVocal();
    struct AudioPart{double at=0;std::vector<float> samples;};
    bool readSelectedAudio(std::vector<AudioPart>&,double& rate,double& perSecond);
    VocalAnalysis analyseSelectedVocal();
    AudioReference analyseSelectedAudio();
    void vocalToMidi();void grooveFromAudio();void chordsFromAudio();void formFromReference();
    void addSongSection(Section);
    void fitGeneratedView();
    void showInstrument();
    void showEditor();
    void updatePianoEditingState();
    bool verifyPianoRoll(const juce::File&);
    void showArrangement();
    void showSectionMenu(int);
    void showClipMenu(int,int);
    int clipIndex() const {if(noClipSelection)return -1;return project.tracks[(size_t)selectedTrack].freeTimeline?selectedClip:selectedSection;}
    Clip& clip(){auto& clips=project.tracks[(size_t)selectedTrack].clips;const int i=clipIndex();return i>=0&&i<(int)clips.size()?clips[(size_t)i]:emptyClip;}
    const Clip& clip()const{const auto& clips=project.tracks[(size_t)selectedTrack].clips;const int i=clipIndex();return i>=0&&i<(int)clips.size()?clips[(size_t)i]:emptyClip;}
    double clipLength()const{return project.clipLength(selectedTrack,clipIndex());}
    double clipStart()const{return clipIndex()<0?timelinePosition():project.clipStart(selectedTrack,clipIndex());}
    void selectClip(int track,int clip,bool keepSelection=false,double at=-1);
    void renameClip(int track,int clip);
    bool clipSelectionSpan(double& from,double& to) const;
    void timelineCommand(int command);
    void moveSelectedClips(int sourceTrack,int anchor,int targetTrack,double beat,bool copy);
    void adoptPlacements(int focusTrack,double focusBeat,const std::vector<ClipPlacement>&);
    void ensureTimelineClip(bool addUndo=true);
    double timelinePosition()const{return editCursor>=0&&!audio.isPlaying()?editCursor:audio.position();}
    void seekTimeline(double beat);
    void togglePlayback();
    void toggleMetronome();
    void regenerate(Scope,bool newTake=true);
    // GENERATE SONG on a worker: one at a time, replaced only if the project is still the one it started from.
    void startSongJob(Project draft,std::uint32_t seed,int candidates);
    void finishSongJob(const std::shared_ptr<SongJob::Result>&);
    void cancelSongJob(const char* reason);
    bool waitForSong(int milliseconds=60000);   // self-tests only: runs the message loop until the song is in place
    void secondChoice();                          // the runner-up of the last GENERATE, while the project is still that song
    static bool sameComposition(Project&,Project&);
    static juce::String compositionOf(Project&);  // what the worker's copy must still match: everything but the plugin states
    std::unique_ptr<SongJob> songJob;
    std::uint64_t songJobId=0,songJobRevision=0,songChoiceRevision=0;
    std::shared_ptr<SongJob::Result> songChoice;size_t songChoiceNext=1;
    std::vector<SongPrint> recentSongs;   // the last songs GENERATE gave, so the next one is another song (this session only)
    void showGenerateMenu();
    void setVariation(int level,int group=-1);void keepPartsClearOfMelody(bool keep);bool layAgain();
    void layOutLength(double seconds);   // the song on a form of about this length
    void layOutStructure(const juce::File& file);
    void askStructureName();
    bool canLayOut();
    void songLaidOut(Project next);
    // Cached views of derived song data: chord names and length are asked for from
    // paint() and the 20 Hz timer, and both were rebuilt from scratch every time.
    const std::vector<std::string>& cachedChordNames();
    double songLength();
    // The track gear opens its VST editor, sample in Studio or guide controls.
    void openInstrumentFor(int track);
    RenderProgressTask* renderAssistantProject(std::shared_ptr<AssistantAudio>,std::function<juce::Result(AssistantAudio&,const std::function<bool()>&,const std::function<void(double)>&)>,std::function<void(juce::Result)>,std::vector<AssistantChange> changes);
    void cancelAssistantProject(RenderProgressTask*);
    void freezeTrack(int track);
    void requestClose(std::function<void()> accepted);
    bool writeLanguageEvidence(const juce::File&);
    void applyLanguage();
    void showPianoTools(int);
    void fitSong();
    void zoomAt(bool editor,double factor,double viewportX);
    void wheelNavigate(bool editor,const juce::MouseEvent&,const juce::MouseWheelDetails&);
    void zoomSelection();
    void loopSelection();
    void suspendFollow();
    bool verifyNavigation(const juce::File&);
    void setLoopRange(double from,double to);
    void toggleLoop();
    void clearLoop();
    void toggleClipLoop();
    bool clipLoopActive() const;
    // What the track actually plays: the plugin's name, the sample's name or the guide sound.
    juce::String soundSourceName(int track);
    // The sound source plus the insert effect's name, as the inspectors show it.
    juce::String sourceWithEffect(int track);
    const juce::String& cachedSourceName(int track);
    // Drag start/end of a slider: one undo step per gesture.
    void trackGesture(juce::Slider&,std::function<void()> onEnd={});
    void checkpointControl(juce::Slider&,bool mix=false);
    static bool inGesture(const juce::Component& c){return (bool)c.getProperties()["fgaGesture"];}
    void checkpoint(const void* control);
    void repaintHeader();
    void useBuiltInSound(int track);
    void browseSamplesFor(int track);
    void toggleTrackLock();
    void toggleClipLock();
    void regenerateEditedClip();
    void applyInstrumentSettings(int track,bool harmony);
    void randomPianoMaterial(bool velocities,bool bass);
    bool writeUiEvidence(const juce::File&);
    bool verifyTargetDurationControl(const juce::File&);
    juce::StringArray iconButtonsWithoutTips();
    bool verifyDawWorkspace(const juce::File&);
    bool verifyPluginWindow(const juce::File&);
    bool verifyExports(const juce::File&,const juce::PluginDescription* effect=nullptr);
    bool verifyLegacyHostedProjects(const juce::File&,const juce::PluginDescription&);
    bool verifyEffectChain(const juce::File&,const juce::PluginDescription&);
    void dismissAuxiliaryWindow(juce::Component&);
    bool verifyWindowFocus(const juce::File&);
    bool verifyAuditRepairs(const juce::File&);
    void showStudio(int tab=0);
    void showMixerRouting(int track=-1);
    void showMixAssistant();bool assistantDemo(const juce::File&);bool uiPreview(const juce::File&);void snapshotPluginWindow(const juce::File&);
    void showMasteringAssistant();
    bool verifyMasteringAssistant(const juce::File&);
    bool writeGroovePreview(const juce::File&);   // WAV previews of the Afro / Latin House grooves (self-test build)
    void showAiComposer();
    bool pluginsBusy()const{return loadingPlugin>0;}
    int trackForSession(std::uint64_t id)const;
    bool validEffectTrack(int track)const{return track==masterEffectTrack||isReturnTrack(track)||juce::isPositiveAndBelow(track,(int)project.tracks.size());}
    Track& effectTrack(int track){return project.effectTarget(track);}
    const Track& effectTrack(int track)const{return project.effectTarget(track);}
    void openCredits(){showAbout();}
    void restoreInterfaceFullScreen(){applyFullScreen(true);}
    bool interfaceFullScreen()const{return appFullScreen;}
    void showEffects(int track,int replaceSlot=0);
    void showEffectChain(int track);
    void addNativeCompressor(int track);
    void addNativeReturn(int track,bool delay);
    void resumeEffectChain();
    void removeEffect(int track,int slot);
    void showEffectMenu(int track,int slot,juce::Component*);
    void renameEffect(int track,int slot,const juce::String&);
    void moveEffect(int track,int slot,int position);
    void openHostedEditor(int track,int slot=0);
    bool hasOpenPluginEditors()const;
    void captureUndoPluginStates();
    void resolveAutomationParameters(int track,int slot);
    void resetAutomationTarget(int track);
    void showAutomationPicker(int track,int source=-100);
    bool automationShowsAllTracks()const{return automationAllTracks;}
    void setAutomationScope(bool all,bool visible=true);
    void selectAutomation(int track,int slot,int index,const juce::String& name,const juce::String& parameterId={});
    void showGuide(bool english=false);
    juce::Result captureAiProject(Project&);
    juce::Result applyAiComposition(const Project&,const Project&,bool listen);
    bool verifyAiComposer(const juce::File&);
    bool verifyTimelineEditing(const juce::File&);
    bool verifyPresentation(const juce::File&);
private:
    friend bool verifyPianoTools(MainComponent&,const juce::File&);
    friend class StudioWindow;
    friend class MasteringAssistantWindow;
    std::unique_ptr<MasteringAssistantWindow> masteringAssistantWindow;
    friend class MixAssistantWindow;
    friend class ProjectAssistantPanel;
    friend class MixerRoutingWindow;
    std::unique_ptr<MixAssistantWindow> mixAssistantWindow;
    friend class GraphicEqWindow;
    std::unique_ptr<GraphicEqWindow> graphicEqWindow;
    std::unique_ptr<EffectChainWindow> effectsWindow;
    std::unique_ptr<StudioWindow> studioWindow;
    std::unique_ptr<MixerRoutingWindow> mixerRoutingWindow;
    std::unique_ptr<AiComposerWindow> aiWindow;
    ActionButton studioButton{"STUDIO"};
    IconButton aiComposeButton{IconButton::Icon::sparkles};
    DawLookAndFeel theme;
    OptionsOverlay options;
    PluginSettings pluginSettings{pluginCatalog};
    std::function<void()> dismissChordPopover;
    juce::Component::SafePointer<juce::CallOutBox> automationPicker;
    PluginBrowser pluginBrowser{pluginCatalog};
    std::uint64_t browserTrackSession=0,suspendedEffectsSession=0;int browserEffectSlot=0;bool effectsBrowser=false,pluginFileDialogOpen=false;
    UpdateOverlay updateOverlay;
    Updater::Checker updater;
    std::unique_ptr<juce::TooltipWindow> tooltips;
    ArrangementView arrangement{*this};PianoRoll piano{*this};
    juce::Viewport arrangementPort,pianoPort,instrumentPort,inspectorPort;
    InspectorDismissButton inspectorCollapse;
    TrackInspector trackInspector{*this};
    DawMixer mixer{*this};
    InspectorResizer inspectorResizer{*this},browserResizer{*this,true};
    bool inspectorVisible=true,mixerVisible=true,followPlayhead=false,mixerReadable=false,mixerBadges=true;   // mixerReadable: wider strips, larger controls
    bool timeDisplay=false;
    juce::String positionLegend;
    DisplayButton positionModeButton;
    IconButton timelineZoomOut{IconButton::Icon::zoomOut},timelineZoomIn{IconButton::Icon::zoomIn};
    ActionButton timelineFitButton{"FIT SONG"};
    juce::Slider timelineZoom;
    static juce::String timeText(double seconds,int decimals=0);
    juce::String rulerText(double beat)const;
    void toggleTimeDisplay();
    int mixerHeight=244,inspectorWidth=248;
    int sampleBrowserWidth=0;   // 0: automatic (a quarter of the window); else dragged by its left edge (saved)
    std::vector<std::string> chordNameCache;
    std::uint32_t chordNameCacheKey=0;
    bool chordNameCacheReady=false;
    double songLengthCache=-1;
    int clampBrowserWidth(int width)const{return std::clamp(width,260,std::max(260,std::min(640,getWidth()/2)));}
    IconButton inspectorToggle{IconButton::Icon::inspector},mixerToggle{IconButton::Icon::mixer},browserToggle{IconButton::Icon::browser},fitSongButton{IconButton::Icon::fitWidth},followButton{IconButton::Icon::follow};
    // Full screen drops the native title bar, so the arranger reaches the screen edges.
    class CreditsButton final:public juce::Button {public:CreditsButton():Button("Credits"){}void paintButton(juce::Graphics&,bool,bool)override{}} creditsButton;
    IconButton fullScreenButton{IconButton::Icon::fullScreen},quitButton{IconButton::Icon::close};
    void applyFullScreen(bool on);
    bool appFullScreen=false,fullScreenApplying=false;juce::Rectangle<int> fullScreenRestore;
    SampleBrowser sampleBrowser{audio};
    bool browserVisible=false;
    InstrumentPanel instrumentPanel{*this};
    enum class Page { arrangement,instrument,editor };
    Page page=Page::arrangement;
    // Window layout: the control bar, the toolbar rows below it (two, three in the MIDI editor)
    // and the status bar.
    static constexpr int controlBarHeight=56,toolRowHeight=36,statusHeight=28;
    int toolbarBottom()const{return controlBarHeight+(page==Page::editor?3:2)*toolRowHeight+(page==Page::arrangement?16:0);}
    juce::Rectangle<int> lcdArea;std::vector<int> lcdDividers;std::vector<juce::Rectangle<int>> toolbarDividers;
    ActionButton backButton{"< ARRANGEMENT"},instrumentButton{"INSTRUMENT PANEL"},editButton{"EDIT MIDI"},leadButton{"GUITAR LEADS"},vocalsButton{"VOCALS PRESENT"},arrangeButton{"NEW ARRANGEMENT"},guitarNotesButton{"NOTES / LANES"};
    IconButton automationButton{IconButton::Icon::automation};
    bool automationAllTracks=false;
    void showAutomationScope(bool enabled);
    juce::Label durationLabel,targetDurationLabel,targetToleranceLabel,targetFitLabel;
    juce::TextEditor targetDurationEditor,targetToleranceEditor;
    bool acceptTargetEdit=false;
    void commitTargetDuration();
    void commitTargetTolerance();
    void refreshTargetDurationEditor();
    juce::ComboBox sectionSelector,panelSections;
    IconButton newButton{IconButton::Icon::newFile},openButton{IconButton::Icon::folder},saveButton{IconButton::Icon::save},saveAsButton{IconButton::Icon::saveAs},exportButton{IconButton::Icon::exportFile},settingsButton{IconButton::Icon::speaker},aboutButton{IconButton::Icon::gear},helpButton{IconButton::Icon::help};
    IconButton playButton{IconButton::Icon::play},stopButton{IconButton::Icon::stop},rewindButton{IconButton::Icon::rewind},undoButton{IconButton::Icon::undo},redoButton{IconButton::Icon::redo};
    IconButton loopButton{IconButton::Icon::loop},metronomeButton{IconButton::Icon::metronome};
    ActionButton songButton{"GENERATE SONG"},trackButton{"NEW TRACK"},sectionButton{"NEW SECTION"},clipButton{"NEW CLIP"},harmonyButton{"NEW CHORDS"},addSectionButton{"+ SECTION"},spotlightButton{"SEARCH"};
    GenerateMenuButton generateMenuButton;
    ActionButton addTrackButton { "+ TRACK" };
    juce::ComboBox genreBox,keyBox,scaleBox,extensionBox,voicingBox,progressionBox,bassBox,stringsBox;
    juce::Slider tempoSlider,swingSlider,densitySlider,humanizeSlider,masterSlider,zoomSlider;
    juce::Label positionLabel,chordsLabel,statusLabel;
    ActionButton soundButton{"INSTRUMENT"},pluginEditorButton{"OPEN VST"},sampleButton{"LOAD SAMPLE"},loadPluginButton{"LOAD VST3 / AU"};
    juce::Slider gainSlider,panSlider,velocitySlider;
    ActionButton muteButton{"MUTE"},soloButton{"SOLO"};
    juce::ToggleButton lockButton{"LOCK TRACK"},lockClipButton{"LOCK CLIP"};
    juce::ComboBox soundBox,gridBox;
    ActionButton brushAccent{"ACCENT"},brushHit{"HIT"},brushGhost{"GHOST"},brushFlam{"FLAM"};
    ActionButton fitNotesButton{"FIT"},scaleGuideButton{"SCALE NOTES"},activeNotesButton{"CURRENT NOTES"};
    IconButton drawTool{IconButton::Icon::pencil},selectTool{IconButton::Icon::pointer},eraseTool{IconButton::Icon::eraser},regenerateClipButton{IconButton::Icon::dice};
    ActionButton quantiseButton{"QUANTISE"},transposeUp{"+12"},transposeDown{"-12"},deleteNotes{"DELETE"},importButton{"IMPORT MIDI"},copyButton{"COPY"},pasteButton{"PASTE"};
    ActionButton sectionLoopButton{"LOOP CLIP"},pianoPlayButton{"PLAY CLIP"};
    ActionButton chordEditButton{"EDIT CHORDS"};
    juce::Label inspectorLabel,editorLabel;
    struct HistoryEntry {Project project;bool mixOnly=false;std::size_t bytes=0;};
    void trimHistory();
    struct BendNotes { std::uint64_t session=0;int clip=-1;std::vector<Note> notes;std::vector<VolumePoint> points; } bendNotes;
    void rememberBends();void followBends();
    std::deque<HistoryEntry> undoStack,redoStack;
    const void* lastCheckpointControl=nullptr;juce::uint32 lastCheckpointTime=0;
    double lastTimerBeat=-1,lastChordEnd=-1;int lastPlayX=-1,soundBoxTrack=-1;
    juce::StringArray sectionSelectorNames;
    std::array<juce::String,maxTracks> sourceNames;std::array<bool,maxTracks> sourceNameCached{};
    std::vector<Note> clipboard;
    std::vector<ClipGroupPiece> timelineClipboard;
    Clip emptyClip;
    bool noClipSelection=false;
    double selectionBeat=0,editCursor=-1;
    double timelineSnap=1;        // the chosen step in beats; -1 = Auto (follows the zoom)
    bool timelineSnapOn=true;juce::TextButton snapButton{"SNAP"};
    IconButton zoomSelectionButton{IconButton::Icon::zoomSelection},loopSelectionButton{IconButton::Icon::loopSelection};
    juce::ComboBox timelineGrid;
    juce::File projectFile;
    bool dirty=false,refreshing=false;
    LoadingView loadingView;bool restoringProject=false,restoreTaskScheduled=false;int restorePluginTotal=0;
    std::deque<std::function<void()>> restorePluginTasks;
    void updateLoadingProgress();
    int loadingPlugin=0;
    unsigned pendingGlobalFeel=0;
    void queueGlobalFeel(juce::Slider&, unsigned);
    void flushGlobalFeel();
    int ticks=0;
    std::unique_ptr<juce::FileChooser> chooser;
#if FGA_SELF_TESTS
    // Exercise the real dialog continuation without depending on native file-dialog input.
    std::function<void(const juce::File&,int,std::function<void(juce::File)>,std::function<void()>)> fileChoiceForTest;
    std::function<void(double)> exportProgressForTest;
    // Click, drag and turn the wheel on every rotary knob of a page; lists the knobs that take a wrong number of Undo steps.
    juce::String knobUndoFaults(juce::Component& page,int& tested);
#endif
    class InstrumentWindow;
    std::unique_ptr<InstrumentWindow> instrumentWindow;
    bool instrumentIsOpen() const;
    class PluginWindow;
    std::vector<std::unique_ptr<PluginWindow>> pluginWindows;
    std::uint64_t lastActivePluginSession=0;int lastActivePluginSlot=0;
    PluginWindow* pluginWindow=nullptr; // most recently raised editor, owned by pluginWindows
    juce::Component::SafePointer<juce::DialogWindow> musicalToolWindow;
    int musicalToolKind=0;
    std::unique_ptr<RenderProgressTask> exportTask;
    std::optional<Project> sampleImportNext;
    std::uint64_t sampleImportProjectRevision=0;int sampleImportNextTrack=-1;
    std::unique_ptr<SampleImportJob> sampleImportJob;
    std::uint64_t sampleImportSession=0;
    std::string sampleImportInstrument,sampleImportPath;
    SamplerSettings sampleImportBefore;
    int sampleImportRoot=60;bool sampleImportRestore=false;
    juce::String lastSampleImportStatus;
    std::uint64_t uiRevision=0;
    // Counts project edits (every checkpoint, also coalesced control steps). A dropped audio file
    // is imported into a copy of the project: only a real edit meanwhile cancels it, not selecting.
    std::uint64_t editRevision=0;
    void refreshControls();
    void refreshTrack();
    void updateSizes();
    void undo(bool redo);
    void save(bool saveAs);
    void createNewProject();
    bool writeProjectFile(const juce::File&);
    void completeCloseChoice(int,std::function<void()>);
    void finishPendingSave(const juce::File&,std::function<void()>);
    bool closePending=false,mediaBusy=false,availabilityUpdating=false;
    std::vector<std::pair<juce::Component::SafePointer<juce::Component>,bool>> restrictedComponents;
    class AutosaveJob;
    std::unique_ptr<AutosaveJob> autosaveJob;
    bool autosaveDue=false;
    int autosaveRequestId=0;
    void autosaveIfIdle(const juce::File& target={});
    void offerRecovery();
    void applyRecovery(const RecoveryOffer&);
    void reportExternal(const juce::String&);
    void presentMissingResources();
    void collectPortable();
    juce::StringArray missingExternal;
    bool recoveryArmed=false;
    void open(const juce::File&,bool recovered=false);
    void restoreInstruments();
    void loadPluginFile(int,const juce::File&,const juce::String& id={},const juce::String& state={});
    void loadPluginDescription(int,const juce::PluginDescription&,const juce::String& state={},bool restoring=false);
    void loadEffectFile(int,const juce::File&,const juce::String& id={},const juce::String& state={},int slot=0);
    void loadEffectDescription(int,const juce::PluginDescription&,const juce::String& state={},bool restoring=false,int slot=0);
    void chooseBrowserRow(const PluginCatalog::BrowserRow&);
    void showPluginMenu(juce::Component* anchor=nullptr);
    void chooseFile(const juce::String&,const juce::String&,int,std::function<void(juce::File)>,std::function<void()> cancelled={},const juce::File& initial={});
    void exportMenu();
    void exportFile(int type,int track,const juce::File& destination={},bool configured=false);
    void loadSampleFile(int,const juce::File&);
    void loadSamplePreset(int,const juce::File&);
    void importAudioTakeAsync(const AudioTake&,bool muted,bool analyse=false);
    // A dropped audio file becomes an audio clip at that beat; the Studio then opens on it, and
    // its trims, speed and gain update the clip (syncAudioRegions).
    void importAudioClip(const juce::File&,int track,double beat,bool openStudio=true);
    bool openStudioAfterImport=false;
    juce::String audioAnalysisSummary(const Track&)const;
    void adaptAudioTrack(int track,int action);
    // Studio trims, Tempo Sync and source BPM applied to the track's audio clips (stems, loops).
    bool syncAudioRegions(int track,const SamplerSettings& before);
    // Start/end trimmed to where the sound begins and ends (leading/trailing silence removed);
    // the caller applies syncAudioRegions with the previous settings.
    bool trimSampleSilence(int track);
    void startSampleImport(int,const juce::File&,SamplerSettings,int root,bool automaticSlices,bool preset,bool restore=false);
    void pollSampleImport();
    void cancelSampleImport();
    bool sampleImportActive()const{return sampleImportJob!=nullptr;}
    juce::String sampleImportMessage()const;
    SampleLoadLimits sampleImportLimits()const;
    void showSampleImportLimits();
    bool waitForSampleImportForTests(int timeoutMs=30000);
    void showAbout();
    bool writeHelpEvidence(const juce::File&);
    void showDocument(const juce::String&,const juce::String&);
    void showAudioSettings();
    void closePluginEditor(int track=-1,int slot=-1);
    void showChordMenu();
    void applyChordMenuChoice(int);
    void showChordCirclePopover(int slot=-1);
    void showSpotlightSearch();
    void showPosition(double beat);
    void timerCallback() override;
    void updateGainDisplay(juce::Slider&,double,const VolumeAutomation&);
    void updatePanDisplay(juce::Slider&,double,const VolumeAutomation&);
    void updateParameterDisplay(juce::Slider&,double,int,const Track&,bool cutoff=false);
    double valueFromControl(const juce::Slider&) const;
    double gainFromControl(const juce::Slider&) const;
    void importFile(const juce::File&,double placeAt=-1);
    void modifySelected(std::function<void(Clip&)>);
    friend class ArrangementView;
    friend class PianoRoll;
    friend class InstrumentPanel;
    friend class TrackInspector;
    friend class InspectorResizer;
    friend class MixerStrip;
    friend class DawMixer;
};
}
