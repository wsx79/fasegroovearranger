// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
// Structures of yours: the sections of a song (kind, name, bars, energy, transitions), kept as small files and laid under any other project.
// The chords stay with each song: a structure has no key and no notes.
#include "core/Project.h"
#include <juce_core/juce_core.h>
#include <cmath>
namespace fga {
inline juce::File structuresFolder(){return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("FS Pitch/Fase Groove Arranger/Structures");}
inline juce::var structureJson(const Project& p){
    juce::Array<juce::var> sections;for(const auto& s:p.sections){auto* a=new juce::DynamicObject;a->setProperty("type",(int)s.type);a->setProperty("bars",s.bars);a->setProperty("name",juce::String::fromUTF8(s.name.c_str()));if(s.energy>=0)a->setProperty("energy",s.energy);if(s.dropGap>0)a->setProperty("dropGap",s.dropGap);if(s.preDropSilence)a->setProperty("preDropSilence",true);if(s.snareRoll)a->setProperty("snareRoll",true);if(s.reverseCrash)a->setProperty("reverseCrash",true);sections.add(juce::var(a));}
    auto* o=new juce::DynamicObject;o->setProperty("format","fase-groove-structure");o->setProperty("sections",sections);return juce::var(o);
}
inline bool readStructure(const juce::var& o,std::vector<SongSection>& out){
    if(!o.isObject()||o["format"].toString()!="fase-groove-structure")return false;const auto* sections=o["sections"].getArray();if(!sections||sections->isEmpty()||sections->size()>64)return false;
    std::vector<SongSection> form;const auto whole=[](const juce::var& v,int low,int high,int& to){if(!(v.isInt()||v.isInt64()||v.isDouble()))return false;const double n=(double)v;if(!(n>=low&&n<=high)||n!=std::floor(n))return false;to=(int)n;return true;};
    for(const auto& a:*sections){SongSection s;int type=0;if(!a.isObject()||!whole(a["type"],0,5,type)||!whole(a["bars"],1,128,s.bars)||!a["name"].isString())return false;s.type=(Section)type;s.name=a["name"].toString().substring(0,64).toStdString();
        if(a.hasProperty("energy")&&!whole(a["energy"],-1,3,s.energy))return false;if(a.hasProperty("dropGap")&&!whole(a["dropGap"],0,8,s.dropGap))return false;
        s.preDropSilence=(bool)a["preDropSilence"];s.snareRoll=(bool)a["snareRoll"];s.reverseCrash=(bool)a["reverseCrash"];form.push_back(std::move(s));}
    out=std::move(form);return true;
}
inline juce::Array<juce::File> savedStructures(const juce::File& folder=structuresFolder()){auto files=folder.findChildFiles(juce::File::findFiles,false,"*.json");files.sort();if(files.size()>64)files.resize(64);return files;}
inline bool saveStructure(const Project& p,const juce::String& name,const juce::File& folder=structuresFolder()){
    const auto clean=juce::File::createLegalFileName(name.trim()).trimCharactersAtEnd(". ").substring(0,64);if(clean.isEmpty()||folder.createDirectory().failed())return false;
    juce::TemporaryFile temp(folder.getChildFile(clean+".json"));return temp.getFile().replaceWithText(juce::JSON::toString(structureJson(p)))&&temp.overwriteTargetFileWithTemporary();
}
inline bool loadStructure(const juce::File& file,std::vector<SongSection>& form){if(file.getSize()>256*1024)return false;juce::var o;return juce::JSON::parse(file.loadFileAsString(),o).wasOk()&&readStructure(o,form);}
}
