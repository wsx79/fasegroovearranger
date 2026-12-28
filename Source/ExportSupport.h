// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "core/Project.h"
#include "FileStamp.h"
#include "../ThirdParty/fasegroovepiano/Source/engine/Theory.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <cmath>
namespace fga {
inline juce::String exportTempo(const Project& project){
    auto value=juce::String(project.settings.bpm,3);while(value.endsWithChar('0'))value=value.dropLastCharacters(1);if(value.endsWithChar('.'))value=value.dropLastCharacters(1);return value;
}
inline juce::String exportKey(const Project& project){return juce::String::fromUTF8(sgk::spelledNote(project.settings.key,project.settings.key,project.settings.scale));}
inline juce::String exportSuffix(const Project& project){return "_"+exportTempo(project)+"bpm_"+juce::File::createLegalFileName(exportKey(project));}
inline juce::File exportNamedFile(const juce::File& chosen,const Project& project,const juce::String& extension){
    const auto given=chosen.getFileNameWithoutExtension(),when=fileStampIn(given);auto name=withoutFileStamp(given);const auto suffix=exportSuffix(project);if(!name.endsWithIgnoreCase(suffix))name+=suffix;
    return chosen.getSiblingFile(name+"_"+(when.isEmpty()?fileStamp():when)+"."+extension);
}
// Every file of one stem export carries the date of its folder.
inline juce::String exportFolderStamp(const juce::File& folder){const auto when=fileStampIn(folder.getFileName());return when.isEmpty()?when:"_"+when;}
inline juce::File exportStemFile(const juce::File& folder,const Project& project,int track,const juce::String& extension){
    return folder.getChildFile(juce::String(rowForTrack(track)+1).paddedLeft('0',2)+"-"+juce::File::createLegalFileName(withoutFileStamp(juce::String::fromUTF8(project.tracks[(size_t)track].name.c_str())))+exportSuffix(project)+exportFolderStamp(folder)+"."+extension);
}
inline juce::String exportTime(double seconds){
    const auto milliseconds=(juce::int64)std::llround(std::max(0.,seconds)*1000.);const auto hours=milliseconds/3600000;
    return (hours>0?juce::String(hours).paddedLeft('0',2)+":":juce::String())+juce::String(milliseconds/60000%60).paddedLeft('0',2)+":"+juce::String(milliseconds/1000%60).paddedLeft('0',2)+"."+juce::String(milliseconds%1000).paddedLeft('0',3);
}
inline juce::String exportChords(const Project& project,int section){juce::StringArray names;for(const auto& name:chordNames(resolveSectionHarmony(project,section)))names.add(juce::String::fromUTF8(name.c_str()));return names.joinIntoString(" - ");}
inline juce::String exportArrangementText(const Project& project){
    juce::String result="Fase Groove Arranger\n"+juce::String::fromUTF8(project.name.c_str())+"\nBPM: "+exportTempo(project)+"\nKey / Tonalita: "+exportKey(project)+" "+juce::String(sgk::scaleName(project.settings.scale))+"\nGenre / Genere: "+juce::String::fromUTF8(genres()[(size_t)std::clamp(project.settings.genre,0,numGenres-1)].c_str())+"\nTime / Tempo: 4/4\n\nArrangement / Arrangiamento (mm:ss.mmm)\n";
    for(int i=0;i<(int)project.sections.size();++i)result+=exportTime(project.secondsAt(project.sectionStart(i)))+" - "+exportTime(project.secondsAt(project.sectionStart(i+1)))+"  "+juce::String::fromUTF8(project.sections[(size_t)i].name.c_str())+"  ("+juce::String(project.sections[(size_t)i].bars)+" bars / battute)  "+exportChords(project,i)+"\n";
    if(project.tempoAutomation.active()){result+="\nMaster tempo / Tempo master (bar: BPM)\n";double last=-1;for(double b=0;b<project.length();b+=4){const double bpm=project.bpmAt(b);if(std::abs(bpm-last)>=.05){result+=juce::String((int)(b/4)+1)+": "+juce::String(bpm,1)+"\n";last=bpm;}}}
    result+="\nEnd / Fine: "+exportTime(project.secondsAt(project.length()))+"\nAudio tails may extend beyond the arrangement. / Le code audio possono proseguire oltre la fine.\n";return result;
}
inline juce::File exportArrangementFile(const juce::File& folder,const Project& project){return folder.getChildFile("Arrangiamento"+exportSuffix(project)+exportFolderStamp(folder)+".txt");}
inline bool writeExportArrangement(const juce::File& folder,const Project& project){
    juce::TemporaryFile temp(exportArrangementFile(folder,project));return temp.getFile().replaceWithText(exportArrangementText(project))&&temp.overwriteTargetFileWithTemporary();
}
}
