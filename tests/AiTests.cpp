// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "../Source/AiComposer.h"
#include <stdexcept>
#include <iostream>
namespace {
void require(bool b,const char* m){if(!b)throw std::runtime_error(m);}
juce::String fixture(){return R"({"title":"Techno","summary":"Six minutes","bpm":138,"key":0,"scale":1,"genre":12,"degrees":[0,5,3,4],"chord_steps":32,"target_seconds":360,"sections":[{"name":"Intro","type":"intro","bars":16},{"name":"Drop","type":"drop","bars":32},{"name":"Outro","type":"outro","bars":16}],"patterns":[{"id":"kick","track":4,"beats":4,"notes":[[0,36,0.5,110],[1,36,0.5,100],[2,36,0.5,110],[3,36,0.5,100]]},{"id":"lead","track":17,"beats":4,"notes":[[0,60,1.5,100],[1,63,0.5,90],[2,67,1,100]]}],"clips":[{"section":0,"pattern":"kick"},{"section":1,"pattern":"kick"},{"section":1,"pattern":"lead"},{"section":2,"pattern":"kick"}]})";}
}
void runAiTests(){
    {
        auto project=fga::newProject(4);const int track=project.addVocalChopsTrack();auto& vocal=project.tracks[(size_t)track];vocal.instrument="sample";vocal.sampler.sliceBase=72;vocal.sampler.sliceCount=3;
        fga::AiOptions options;options.tracks={track};options.wholeSong=false;options.model="test";options.prompt="sparse vocal chops";
        const auto context=juce::JSON::parse(fga::aiContext(project,options));const auto item=context["enabled_tracks"][0];
        require(item["role"].toString()=="vocal_chops"&&(int)item["low"]==72&&(int)item["high"]==74,"AI receives vocal slice role and actual key range");
        auto plan=juce::JSON::parse(fixture());plan["patterns"].getArray()->getReference(1).getDynamicObject()->setProperty("track",track);options.wholeSong=true;options.tracks={4,track};fga::Project result;result.name="KEEP";juce::String summary;
        auto invalid=fga::aiCompile(project,options,juce::JSON::toString(plan),result,summary);require(invalid.failed()&&invalid.getErrorMessage().contains("mapped slice keys")&&result.name=="KEEP","AI rejects unmapped vocal triggers atomically");
        auto& notes=*plan["patterns"].getArray()->getReference(1)["notes"].getArray();for(int i=0;i<notes.size();++i)notes.getReference(i).getArray()->getReference(1)=72+i;
        require(fga::aiCompile(project,options,juce::JSON::toString(plan),result,summary).wasOk(),"AI accepts mapped vocal triggers");
    }
    {auto project=fga::newProject(31);fga::AiOptions options;options.model="test-model";options.prompt="test melody";options.wholeSong=false;options.tracks={0};project.tracks[0].locked=true;fga::AiHttpRequest request;if(fga::aiHttpRequest(project,options,request).wasOk())throw std::runtime_error("locked track must be rejected before HTTP");project.tracks[0].locked=false;options.tracks={(int)project.tracks.size()};if(fga::aiHttpRequest(project,options,request).wasOk())throw std::runtime_error("missing track must be rejected before HTTP");}

    auto base=fga::newProject(1);base.tracks[4].instrument="plugin";base.tracks[4].instrumentPath="/PRIVATE/kick.vst3";base.tracks[4].instrumentId="PRIVATE-ID";base.tracks[4].instrumentState="PRIVATE-STATE";base.tracks[4].effects.push_back({1,"","Private effect","/PRIVATE/fx.vst3","","PRIVATE-FX",false});base.tracks[4].gain=.42;
    fga::AiOptions o;o.model="qwen3:8b";o.tracks={4,17};o.prompt="Una canzone techno di 6 minuti";o.key="secret-key";
    require(!fga::aiContext(base,o).contains("PRIVATE")&&!fga::aiContext(base,o).contains(o.key),"AI context excludes credentials, paths and plugin states");
    for(int i=0;i<(int)fga::AiProvider::count;++i){o.provider=(fga::AiProvider)i;o.model=i==6?"openrouter/free":"qwen3:8b";fga::AiHttpRequest request;require(fga::aiHttpRequest(base,o,request).wasOk(),"provider request formats");require(request.body.contains("Six")||request.body.contains("task"),"musical request sent");require(!request.body.contains(o.key)&&!request.url.contains(o.key),"API keys absent from URL/body");require(request.body.contains("messages")||request.body.contains("contents"),"provider payload includes musical context");}
    o.model="qwen3:8b";
    fga::Project song;juce::String summary;require(fga::aiCompile(base,o,fixture(),song,summary).wasOk(),"valid AI composition compiles");require(song.settings.chordSteps==32&&song.settings.chordCount==4&&song.settings.degrees[1]==5,"AI harmony metadata matches its chord display");require(song.settings.freeTempo&&song.settings.bpm==138&&std::abs(song.sectionStart((int)song.sections.size())*60/138-360)<.01,"six-minute techno retains 138 BPM beyond family presets");
    {
        fga::Project checked;auto valid=juce::JSON::parse(fixture());valid.getDynamicObject()->setProperty("degrees",juce::Array<juce::var>{1,4,2,5});
        require(fga::aiCompile(base,o,juce::JSON::toString(valid),checked,summary).wasOk()&&checked.settings.degrees[0]==1&&checked.settings.degrees[1]==4&&checked.settings.degrees[2]==2&&checked.settings.degrees[3]==5,"zero-based progressions without the tonic are never inferred to be one-based");
        const auto unchanged=juce::JSON::toString(fga::projectJson(checked),false,17);
        for(double degree:{-1.,7.,8.,1.5}){auto invalid=juce::JSON::parse(fixture());invalid.getDynamicObject()->setProperty("degrees",juce::Array<juce::var>{degree});const auto error=fga::aiCompile(base,o,juce::JSON::toString(invalid),checked,summary);require(error.failed()&&error.getErrorMessage().contains("0..6")&&juce::JSON::toString(fga::projectJson(checked),false,17)==unchanged,"invalid AI degrees are rejected with the zero-based range, without clamping or mutating the project");}
        require(fga::aiSystemPrompt().contains("zero-based")&&fga::aiSystemPrompt().contains("1 to 8 entries"),"AI prompt distinguishes progression length from zero-based degree indices");
    }
    require(song.tracks[4].instrumentPath==base.tracks[4].instrumentPath&&song.tracks[4].instrumentState=="PRIVATE-STATE"&&song.tracks[4].gain==.42,"AI preserves assigned plugins, state and mix");
    require(!song.tracks[17].clips[1].notes.empty(),"chosen instruments receive new song MIDI");
    {auto preserved=base;for(int track=0;track<(int)base.tracks.size();++track)if(std::find(o.tracks.begin(),o.tracks.end(),track)==o.tracks.end()){if(!preserved.tracks[(size_t)track].freeTimeline){auto& clips=preserved.tracks[(size_t)track].clips;for(size_t c=0;c<clips.size();++c){clips[c].position=base.clipStart(track,(int)c);clips[c].span=base.clipLength(track,(int)c);clips[c].role=(int)base.sections[c].type;}}require(song.tracks[(size_t)track].clips==preserved.tracks[(size_t)track].clips,"new song preserves every excluded track");}}
    // The form lasts what was asked over a longer open song too. The tracks left out stay whole; with every track enabled nothing of it is left.
    {auto longer=fga::newProject(1);longer.sections.back().bars=128;longer.normalise();require(longer.length()*60/138>400,"the open song is longer than the one asked for");
        auto form=[](const fga::Project& p){return p.sectionStart((int)p.sections.size())*60/138;};fga::Project result;
        require(fga::aiCompile(longer,o,fixture(),result,summary).wasOk()&&std::abs(form(result)-360)<.01&&result.length()==longer.length(),"six-minute form over a longer song, whose other tracks stay whole");
        auto all=o;all.tracks.clear();for(int t=0;t<(int)longer.tracks.size();++t)all.tracks.push_back(t);
        require(fga::aiCompile(longer,all,fixture(),result,summary).wasOk()&&std::abs(form(result)-360)<.01&&std::abs(result.length()*60/138-360)<.01,"with every track enabled the whole song lasts what was asked");}
    const auto& lead=song.tracks[17].clips[1].notes;for(size_t i=0;i+1<lead.size();++i)require(lead[i].start+lead[i].length<=lead[i+1].start+1./960.,"AI lead remains monophonic");
    fga::Project saved;require(fga::projectFromJson(fga::projectJson(song),saved).wasOk()&&saved.settings.bpm==138&&saved.settings.freeTempo,"AI BPM round-trips in .fga");fga::applyGenre(saved,1);require(!saved.settings.freeTempo,"manual genre selection restores its preset tempo policy");
    const auto before=juce::JSON::toString(fga::projectJson(song),false,17);auto bad=juce::JSON::parse(fixture());bad["patterns"][0].getDynamicObject()->setProperty("track",0);require(fga::aiCompile(base,o,juce::JSON::toString(bad),song,summary).failed(),"disabled track rejected");require(juce::JSON::toString(fga::projectJson(song),false,17)==before,"failed AI response is transactional");
    for(auto text:{juce::String("not json"),fixture().replace("[0,36,0.5,110]","[0,999,0.5,110]"),fixture().replace("[0,36,0.5,110]","[0,36,-1,110]"),fixture().replace("\"pattern\":\"kick\"","\"pattern\":\"missing\""),fixture().replace("\"id\":\"lead\"","\"id\":\"kick\"")})require(fga::aiCompile(base,o,text,song,summary).failed(),"malformed notes, unknown patterns, duplicate IDs rejected");
    require(fga::aiCompile(base,o,fixture().replace("[1,63,0.5,90]","[0,63,0.5,90]"),song,summary).wasOk(),"simultaneous AI lead notes are repaired instead of rejecting a song");
    require(song.tracks[17].clips[1].notes.size()==(size_t)(song.clipLength(17,1)/4)*2&&song.tracks[17].clips[1].notes.front().pitch==60&&summary.contains("voices removed"),"strongest simultaneous lead voice is retained and repair is reported");
    require(fga::aiCompile(base,o,fixture().replace("[1,63,0.5,90]","[3.75,63,2,90]"),song,summary).wasOk(),"AI note tail beyond pattern is trimmed");
    for(const auto& note:song.tracks[17].clips[1].notes)require(note.start+note.length<=std::floor(note.start/4)*4+4+1.e-9,"repaired tails cannot bleed into the next pattern repeat");
    require(fga::aiCompile(base,o,"```json\n"+fixture()+"\n```",song,summary).wasOk(),"JSON fences from models accepted");o.seconds=240;require(fga::aiCompile(base,o,fixture(),song,summary).wasOk()&&std::abs(song.sectionStart((int)song.sections.size())*60/138-240)<1.,"explicit duration overrides model duration, within half a bar");o.seconds=0;
    auto phrased=juce::JSON::parse(fixture());phrased["sections"][0].getDynamicObject()->setProperty("bars",32);phrased["sections"][1].getDynamicObject()->setProperty("bars",128);phrased["sections"][2].getDynamicObject()->setProperty("bars",48);require(fga::aiCompile(base,o,juce::JSON::toString(phrased),song,summary).wasOk()&&song.sections[0].bars==32&&song.sections[1].bars==128&&song.sections[2].bars==47,"duration fitting preserves DJ phrases, adjusting the ending first");
    phrased["clips"].getArray()->add(juce::JSON::parse(R"({"section":2,"pattern":"lead","offset":188,"repeat":false})"));require(fga::aiCompile(base,o,juce::JSON::toString(phrased),song,summary).wasOk()&&song.tracks[17].clips[2].notes.front().start==184,"closing fills move with the resized section ending");
    auto crash=juce::JSON::parse(fixture());crash["patterns"][0].getDynamicObject()->setProperty("track",16);o.tracks={16,17};require(fga::aiCompile(base,o,juce::JSON::toString(crash),song,summary).wasOk()&&song.tracks[16].clips[0].notes[0].pitch==49&&song.tracks[16].clips[0].notes[0].lane==12,"AI percussion follows the existing kit mapping");o.tracks={4,17};
    base.tracks[0].locked=true;require(fga::aiCompile(base,o,fixture(),song,summary).failed(),"full-song AI respects locks");base.tracks[0].locked=false;
    auto edit=base;edit.sections={{fga::Section::main,4,"Main"},{fga::Section::drop,4,"Drop"},{fga::Section::outro,4,"Outro"}};edit.normalise();edit.tracks[4].clips[0].locked=true;o.wholeSong=false;bad=juce::JSON::parse(fixture());for(int i=0;i<3;++i)bad["sections"][i].getDynamicObject()->setProperty("bars",4);
    require(fga::aiCompile(edit,o,juce::JSON::toString(bad),song,summary).wasOk(),"selected-track AI rewrite");require(song.settings.bpm==edit.settings.bpm&&song.sections[1].bars==4,"track editing preserves shared tempo and form");
    require(song.tracks[4].clips[0]==edit.tracks[4].clips[0]&&song.tracks[0].clips==edit.tracks[0].clips,"locked clips and unselected tracks untouched");
    edit.detachTrack(4);const auto locked=edit.tracks[4].clips[0];require(fga::aiCompile(edit,o,juce::JSON::toString(bad),song,summary).wasOk(),"selected AI can rewrite independent timelines");const int li=song.clipAtBeat(4,1);require(li>=0&&song.tracks[4].clips[(size_t)li].locked&&song.tracks[4].clips[(size_t)li].notes==locked.notes,"locked independent clip notes retained exactly");
    o.provider=fga::AiProvider::openai;o.key="bad\nheader";fga::AiHttpRequest request;require(fga::aiHttpRequest(base,o,request).failed(),"header injection rejected");o.provider=fga::AiProvider::ollama;o.endpoint="file:///etc/passwd";require(fga::aiHttpRequest(base,o,request).failed(),"non-HTTP Ollama endpoint rejected");
    juce::String address;
    for(const auto& input:{"127.0.0.1:11434"," http://127.0.0.1:11434/ ","http://127.0.0.1:11434/api","http://127.0.0.1:11434/api/chat","http://127.0.0.1:11434/v1",""})
        require(fga::aiOllamaEndpoint(input,address).wasOk()&&address=="http://127.0.0.1:11434","Ollama accepts common server address forms without duplicating API paths");
    for(const auto& input:{"file:///etc/passwd","http://user:password@localhost:11434","http://localhost:11434?key=secret","http://local\nhost:11434"})
        require(fga::aiOllamaEndpoint(input,address).failed(),"Ollama rejects credentials, query strings and unsafe addresses");
    o.key.clear();o.endpoint="localhost:11434/api/chat";
    require(fga::aiHttpRequest(base,o,request).wasOk()&&!request.headers.contains("Authorization")&&request.url=="http://localhost:11434/api/chat","local composition works without a key at normalized endpoint");
    const auto payload=juce::JSON::parse(request.body);
    require(payload.hasProperty("think")&&!(bool)payload["think"]&&(int)payload["options"]["num_ctx"]==16384,"local request limits memory and disables Qwen3 reasoning to produce MIDI JSON");
    o.provider=fga::AiProvider::openai;require(fga::aiHttpRequest(base,o,request).failed(),"online services still require their API key");
    juce::String response;
    require(fga::aiResponse(fga::AiProvider::openai,juce::JSON::parse(R"({"choices":[{"finish_reason":"length","message":{"content":"partial"}}]})"),response).failed(),"truncated output cannot become a song");
    const std::array<juce::String,4> replies{R"({"choices":[{"message":{"content":"{}"}}]})",R"({"content":[{"type":"text","text":"{}"}]})",R"({"candidates":[{"content":{"parts":[{"text":"{}"}]}}]})",R"({"message":{"content":"{}"}})"};
    for(int i=0;i<4;++i)require(fga::aiResponse((fga::AiProvider)i,juce::JSON::parse(replies[(size_t)i]),response).wasOk()&&response=="{}","four provider response envelopes");
    // Stable preference IDs, current presets and fixed origins for every service.
    require((int)fga::AiProvider::ollama==3&&(int)fga::AiProvider::deepseek==4,"existing provider preferences retain their meanings");
    const std::array<juce::String,7> hosts{"api.openai.com","api.anthropic.com","generativelanguage.googleapis.com","127.0.0.1","api.deepseek.com","api.groq.com","openrouter.ai"};
    fga::AiOptions cloud;cloud.prompt="write a song";cloud.tracks={4,17};cloud.key="fixture-secret";cloud.endpoint="http://127.0.0.1:11434";
    for(int i=0;i<(int)fga::AiProvider::count;++i){
        cloud.provider=(fga::AiProvider)i;const auto suggestions=fga::aiSuggestedModels(cloud.provider);cloud.model=suggestions.isEmpty()?"qwen3:8b":suggestions[0];
        require(fga::aiSetupUrl(cloud.provider).startsWith("https://"),"each service has an official setup link");
        fga::AiHttpRequest compose,catalogue;
        require(fga::aiHttpRequest(base,cloud,compose).wasOk()&&juce::URL(compose.url).getDomain()==hosts[(size_t)i],"generation uses the selected official origin");
        require(fga::aiModelsRequest(cloud,{},catalogue).wasOk()&&juce::URL(catalogue.url).getDomain()==hosts[(size_t)i],"model listing cannot leak a cloud key to the Ollama server");
        require(catalogue.body.isEmpty()&&!catalogue.url.contains(cloud.key)&&!compose.body.contains(cloud.key),"catalogue sends no musical context and key stays in headers");
        require((i==3)==!catalogue.headers.contains(cloud.key),"local discovery never receives a cloud credential");
        const auto fields=juce::JSON::parse(compose.body);
        if(cloud.provider==fga::AiProvider::groq)require((int)fields["max_completion_tokens"]==4096&&fields["reasoning_effort"].toString()=="low","Groq output budget fits free-tier limits better than the paid-service budget");
        if(cloud.provider==fga::AiProvider::deepseek)require(fields["thinking"]["type"].toString()=="disabled"&&fields.hasProperty("max_tokens"),"DeepSeek returns final JSON without a reasoning budget");
        if(cloud.provider==fga::AiProvider::openrouter)require(fields["model"].toString()=="openrouter/free"&&!fields.hasProperty("models")&&!fields.hasProperty("tools"),"free router has no paid model fallback or tool charges");
        auto invalid=cloud;invalid.key="bad\nheader";if(i!=3)require(fga::aiModelsRequest(invalid,{},catalogue).failed(),"discovery rejects header injection");
        invalid=cloud;invalid.key.clear();if(i!=3)require(fga::aiModelsRequest(invalid,{},catalogue).failed(),"online model listing requires the selected service key");
        invalid=cloud;invalid.model="model?key=secret";require(fga::aiHttpRequest(base,invalid,compose).failed(),"model IDs cannot inject URLs or query strings");
    }
    cloud.provider=fga::AiProvider::openrouter;cloud.model="openai/gpt-6.1-sol";fga::AiHttpRequest blocked;
    require(fga::aiHttpRequest(base,cloud,blocked).failed(),"OpenRouter Free rejects manually entered paid models");
    cloud.provider=(fga::AiProvider)100;require(fga::aiHttpRequest(base,cloud,blocked).failed()&&fga::aiModelsRequest(cloud,{},blocked).failed(),"unknown services do not fall through to another provider");
    for(const auto provider:{fga::AiProvider::deepseek,fga::AiProvider::groq,fga::AiProvider::openrouter}){
        require(fga::aiResponse(provider,juce::JSON::parse(R"({"choices":[{"message":{"reasoning_content":"private thoughts","content":"{}"}}]})"),response).wasOk()&&response=="{}","compatible providers use final content only");
        require(fga::aiResponse(provider,juce::JSON::parse(R"({"choices":[{"finish_reason":"length","message":{"content":"{}"}}]})"),response).failed(),"compatible provider truncation cannot be applied");
        const auto failure=fga::aiResponse(provider,juce::JSON::parse(R"({"error":{"message":"fixture-secret"}})"),response);
        require(failure.failed()&&!failure.getErrorMessage().contains("fixture-secret"),"embedded provider errors never echo credentials");
    }
    juce::StringArray listed;juce::String next;
    auto catalogue=juce::JSON::parse(R"({"models":[{"name":"models/gemini-3.8-flash","supportedGenerationMethods":["generateContent"]},{"name":"models/gemini-3.1-pro-preview","supportedGenerationMethods":["generateContent"]},{"name":"models/gemini-embedding","supportedGenerationMethods":["embedContent"]},{"name":"models/gemini-image","supportedGenerationMethods":["generateContent"]}],"nextPageToken":"page/+?&"})");
    require(fga::aiReadModels(fga::AiProvider::gemini,catalogue,listed,next).wasOk()&&listed==juce::StringArray{"gemini-3.8-flash","gemini-3.1-pro-preview"}&&next=="page/+?&","Gemini catalogue selects text generation and pagination cursor");
    cloud.provider=fga::AiProvider::gemini;require(fga::aiModelsRequest(cloud,next,blocked).wasOk()&&blocked.url.contains("pageToken=page%2F%2B%3F%26"),"catalogue cursors are escaped query data");
    listed.clear();catalogue=juce::JSON::parse(R"({"data":[{"id":"claude-sonnet-5-5"},{"id":"claude-retired","lifecycle":"retired"}],"has_more":true,"last_id":"claude-sonnet-5-5"})");
    require(fga::aiReadModels(fga::AiProvider::anthropic,catalogue,listed,next).wasOk()&&listed.size()==1&&next=="claude-sonnet-5-5","Anthropic catalogue excludes retired models and follows last_id");
    listed.clear();catalogue=juce::JSON::parse(R"({"data":[{"id":"gpt-6.1-sol"},{"id":"gpt-6.1-sol"},{"id":"gpt-audio"},{"id":"gpt-image-1"},{"id":"text-embedding-3-small"},{"id":"whisper-1"},{"id":"bad\nheader"}]})");
    require(fga::aiReadModels(fga::AiProvider::openai,catalogue,listed,next).wasOk()&&listed==juce::StringArray{"gpt-6.1-sol"},"OpenAI catalogue deduplicates and excludes audio, image, embeddings and invalid IDs");
    listed.clear();catalogue=juce::JSON::parse(R"({"data":[{"id":"openai/gpt-oss-20b","active":true},{"id":"whisper-large-v3"},{"id":"llama-prompt-guard-2"},{"id":"retired","active":false}]})");
    require(fga::aiReadModels(fga::AiProvider::groq,catalogue,listed,next).wasOk()&&listed==juce::StringArray{"openai/gpt-oss-20b"},"Groq catalogue excludes non-composers and inactive models");
    listed.clear();catalogue=juce::JSON::parse(R"({"data":[{"id":"deepseek-flash"},{"id":"deepseek-v4-pro"}]})");
    require(fga::aiReadModels(fga::AiProvider::deepseek,catalogue,listed,next).wasOk()&&listed.size()==2,"DeepSeek lists current text models");
    listed.clear();catalogue=juce::JSON::parse(R"({"data":[{"id":"maker/text:free","pricing":{"prompt":"0","completion":"0.0"},"architecture":{"output_modalities":["text"]}},{"id":"maker/paid:free","pricing":{"prompt":"0","completion":"0.1"},"architecture":{"output_modalities":["text"]}},{"id":"maker/missing:free","architecture":{"output_modalities":["text"]}},{"id":"maker/other","pricing":{"prompt":"0","completion":"0"},"architecture":{"output_modalities":["text"]}},{"id":"maker/image:free","pricing":{"prompt":"0","completion":"0"},"architecture":{"output_modalities":["image"]}}]})");
    require(fga::aiReadModels(fga::AiProvider::openrouter,catalogue,listed,next).wasOk()&&listed==juce::StringArray{"maker/text:free"},"OpenRouter only lists explicit zero-priced free text variants");
    {   // The notes of the model against the lead, the bass and the ranges; what was asked is remembered, the key never.
        auto p=fga::newProject(0);const int sub=p.addPartTrack(1);for(auto& t:p.tracks)for(auto& c:t.clips)c.notes.clear();
        p.tracks[17].clips[1].notes={{0,4,72,100,0}};p.tracks[1].clips[1].notes={{0,4,33,100,0}};p.tracks[0].clips[1].notes={{0,4,60,80,0},{0,4,64,80,0},{0,4,71,80,0}};p.tracks[(size_t)sub].clips[1].notes={{0,4,45,100,0}};p.tracks[0].clips[2].notes={{0,4,71,80,0}};p.tracks[17].clips[2].notes={{0,4,72,100,0}};p.tracks[0].clips[2].locked=true;
        fga::AiOptions a;a.tracks={0,17,1,sub};a.model="m";a.prompt="  idea  ";a.key="fixture-secret";const auto lead=p.tracks[17].clips[1].notes,held=p.tracks[0].clips[2].notes;const auto done=fga::aiReconcile(p,a);
        require(done.moved+done.removed>=2&&p.tracks[17].clips[1].notes==lead,"the accompaniment gives way to the lead, never the other way");
        for(const auto& n:p.tracks[0].clips[1].notes)require(std::abs(n.pitch-72)%12!=1,"no semitone is held against the lead");
        require(p.tracks[(size_t)sub].clips[1].notes[0].pitch==33&&p.tracks[0].clips[2].notes==held,"the sub goes under the bass and a locked clip is only listened to");
        const auto again=fga::aiReconcile(p,a);require(again.moved==0&&again.removed==0,"checked notes are left as they are");
        for(int i=0;i<30;++i)fga::aiRemember(p,a,"2026-01-01 10:"+juce::String(i));require(p.aiRequests.size()==fga::Project::maxAiRequests&&p.aiRequests.back().when=="2026-01-01 10:29"&&p.aiRequests.back().prompt=="idea"&&p.aiRequests.back().service=="Ollama"&&!juce::JSON::toString(fga::projectJson(p)).contains("fixture-secret"),"the last requests are kept, without the key");
    }
    cloud.provider=fga::AiProvider::openrouter;
    require(fga::aiModels(cloud,listed,[]{return false;},[&](const fga::AiHttpRequest&,juce::var& root){root=catalogue;return juce::Result::ok();}).wasOk()&&listed==juce::StringArray{"openrouter/free","maker/text:free"},"free router stays selectable after refreshing its variants");
    // Exercise the complete catalogue operation with deterministic HTTPS replies.
    cloud.provider=fga::AiProvider::gemini;int requests=0;
    auto fetch=[&](const fga::AiHttpRequest& request,juce::var& root){
        require(request.url.startsWith("https://generativelanguage.googleapis.com/")&&request.headers.contains("fixture-secret")&&request.body.isEmpty(),"paginated catalogue stays on the service origin without project data");
        if(++requests==1)root=juce::JSON::parse(R"({"models":[],"nextPageToken":"second"})");
        else{require(request.url.contains("pageToken=second"),"subsequent catalogue page uses the service cursor");root=juce::JSON::parse(R"({"models":[{"name":"models/gemini-3.8-flash","supportedGenerationMethods":["generateContent"]}]})");}
        return juce::Result::ok();
    };
    require(fga::aiModels(cloud,listed,[]{return false;},fetch).wasOk()&&requests==2&&listed==juce::StringArray{"gemini-3.8-flash"},"catalogue continues through empty eligible pages");
    requests=0;require(fga::aiModels(cloud,listed,[]{return false;},[&](const fga::AiHttpRequest&,juce::var& root){if(++requests==2)return juce::Result::fail("quota");root=juce::JSON::parse(R"({"models":[{"name":"models/gemini-3.8-flash","supportedGenerationMethods":["generateContent"]}],"nextPageToken":"next"})");return juce::Result::ok();}).failed()&&listed.isEmpty(),"failed later page never exposes a partial catalogue");
    requests=0;require(fga::aiModels(cloud,listed,[]{return true;},fetch).failed()&&listed.isEmpty()&&requests==0,"cancelled discovery sends no further request");
    requests=0;require(fga::aiModels(cloud,listed,[]{return false;},[&](const fga::AiHttpRequest&,juce::var& root){++requests;root=juce::JSON::parse(R"({"models":[],"nextPageToken":"same"})");return juce::Result::ok();}).failed()&&listed.isEmpty()&&requests==2,"cyclic pagination is bounded and cannot publish fake models");
    std::cout<<"AI composition: real MIDI, arrangement duration, routing, locks, validation and seven provider envelopes/catalogues passed\n";
}
int runAiHttpTest(const juce::String& endpoint,bool cancel){auto p=fga::newProject(1);fga::AiOptions o;o.provider=fga::AiProvider::ollama;o.model="qwen3:8b";o.endpoint=endpoint;o.tracks={4,17};o.prompt="techno 6 minutes";fga::Project out;juce::String summary;const auto started=juce::Time::getMillisecondCounterHiRes();auto r=fga::aiGenerate(p,o,out,summary,[=]{return cancel&&juce::Time::getMillisecondCounterHiRes()-started>200;});if(cancel){require(r.failed()&&r.getErrorMessage().contains("cancelled"),"cancel interrupted the HTTP request");return 0;}if(r.failed()){std::cerr<<r.getErrorMessage()<<"\n";return 1;}require(out.settings.bpm==138&&std::abs(out.sectionStart((int)out.sections.size())*60/138-360)<.01,"HTTP model response writes six-minute MIDI");return 0;}

int runAiModelsTest(const juce::String& endpoint,bool cancel){
    juce::StringArray models;const auto started=juce::Time::getMillisecondCounterHiRes();
    auto result=fga::aiOllamaModels(endpoint,models,[=]{return cancel&&juce::Time::getMillisecondCounterHiRes()-started>200;});
    if(cancel){require(result.failed()&&result.getErrorMessage().contains("cancelled"),"model discovery cancels a stalled connection");return 0;}
    if(result.failed()){require(models.isEmpty(),"failed discovery never supplies nonexistent models");std::cerr<<result.getErrorMessage()<<"\n";return 1;}
    require(models==juce::StringArray{"qwen2.5:7b","qwen3:8b"},"discovery reads installed local models, deduplicates and excludes cloud models");return 0;
}
