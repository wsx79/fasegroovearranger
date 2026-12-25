// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <juce_core/juce_core.h>
namespace fga {
// DATE AND TIME IN EVERY NAME: whatever the user saves or exports says when, as 2026-12-23_18-05-42 (local time; it sorts by itself and is legal on every system).
inline constexpr int fileStampLength=19;
inline juce::String fileStamp(juce::Time when=juce::Time::getCurrentTime()){return when.formatted("%Y-%m-%d_%H-%M-%S");}
inline int fileStampAt(const juce::String& name){
    static constexpr const char* shape="0000-00-00_00-00-00";
    for(int at=name.length()-fileStampLength;at>=0;--at){bool fits=true;for(int i=0;i<fileStampLength&&fits;++i){const auto c=name[at+i];fits=shape[i]=='0'?(c>='0'&&c<='9'):c==(juce::juce_wchar)shape[i];}if(fits)return at;}return -1;
}
inline juce::String fileStampIn(const juce::String& name){const int at=fileStampAt(name);return at<0?juce::String():name.substring(at,at+fileStampLength);}
// The name the user gave, without the date.
inline juce::String withoutFileStamp(const juce::String& name){const int at=fileStampAt(name);if(at<0)return name;return (name.substring(0,at).trimCharactersAtEnd("_ ")+name.substring(at+fileStampLength)).trim();}
// A name typed without its extension gets it added, never put in the place of what follows a dot: "Song v1.2" is saved as "Song v1.2.fga".
inline juce::File withChosenExtension(const juce::File& chosen,const juce::String& filter){
    if(chosen==juce::File()||!filter.startsWith("*.")||filter.containsAnyOf(";,"))return chosen;
    const auto extension=filter.substring(1);if(chosen.hasFileExtension(extension))return chosen;
    static const juce::StringArray others{".wav",".mp3",".mid",".midi",".aif",".aiff",".flac",".ogg",".fga",".fgs",".fgapreset"};
    return chosen.getSiblingFile((others.contains(chosen.getFileExtension(),true)?chosen.getFileNameWithoutExtension():chosen.getFileName())+extension);
}
// A name that already says when keeps its date: it is the one the dialog proposed.
inline juce::File stampedFile(const juce::File& chosen){
    if(chosen==juce::File()||fileStampAt(chosen.getFileNameWithoutExtension())>=0)return chosen;
    return chosen.getSiblingFile(chosen.getFileNameWithoutExtension()+"_"+fileStamp()+chosen.getFileExtension());
}
}
