// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "core/SongChoice.h"
#include <juce_events/juce_events.h>
#include <atomic>
#include <functional>
#include <memory>
namespace fga {
// GENERATE SONG away from the message thread: it writes the versions on its own copy of the project (songDraft: no hosted plugin state in it)
// and hands the chosen one back on the message thread. It never touches the open project: the owner compares and replaces it. Stopping the
// thread, from any side, stops the choice within one version.
class SongJob : public juce::Thread, private juce::Thread::Listener {
public:
    struct Result {Project before,song;SongChoice choice;std::uint32_t seed=0;double seconds=0;};
    using Done=std::function<void(std::shared_ptr<Result>)>;
    SongJob(Project draft,std::uint32_t songSeed,std::vector<SongPrint> heard,int versions,Done done):Thread("Song writer",8*1024*1024),result(std::make_shared<Result>()),recent(std::move(heard)),candidates(versions),complete(std::move(done)){
        result->before=std::move(draft);result->seed=songSeed;addListener(this);}
    ~SongJob()override{signalThreadShouldExit();stopThread(-1);removeListener(this);}
    void run()override{
        const auto began=juce::Time::getMillisecondCounterHiRes();result->song=result->before;
        result->seed=composeSong(result->song,result->seed,recent,candidates,&result->choice,&stop);
        if(!result->seed||threadShouldExit())return;
        result->seconds=(juce::Time::getMillisecondCounterHiRes()-began)/1000.;
        juce::MessageManager::callAsync([callback=complete,answer=std::move(result)]{callback(answer);});
    }
private:
    void exitSignalSent()override{stop.store(true);}
    std::shared_ptr<Result> result;std::vector<SongPrint> recent;int candidates;Done complete;std::atomic<bool> stop{false};
};
}
