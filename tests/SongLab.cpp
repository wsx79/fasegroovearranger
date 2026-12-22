// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
// THE SONG LAB: what GENERATE SONG chooses, heard without knowing which is which. See docs/SONG_LAB.md.
//   make FOLDER [--genre N] [--project FILE] [--rounds N] [--seed N] [--vocals]   the songs of a session, their sheet and their key
//   replay FOLDER        writes the session again from what it saved and compares every note
//   reveal FOLDER        reads the filled sheet and opens the key
//   calibrate [--songs N] [--base N] [--genre N]   the readings behind the choice, style by style, candidates against winners
#include "../Source/ProjectIO.h"
#include "../Source/core/SongChoice.h"
#include <algorithm>
#include <iostream>
#include <map>
using namespace fga;
namespace {
struct Style {const char* name;const char* question;};
const Style styles[numGenres]{
    {"Piano House","Il riff di pianoforte si riconosce subito, e la risposta della mano destra dice qualcosa di nuovo?"},
    {"Soulful","Rhodes, chitarra e basso lasciano posto alla melodia e alla voce?"},
    {"Deep House","L'ultimo drop fa muovere il giro senza perdere l'ipnosi?"},
    {"Gospel","Le voci interne del pianoforte tendono e risolvono?"},
    {"Jackin' House","Tutti suonano con lo stesso swing, e le chiusure delle frasi cambiano?"},
    {"Jackin' Piano","Le note corte e quelle tenute rispondono tra loro, frase per frase?"},
    {"UK Garage","Chitarra, melodia e charleston saltano insieme?"},
    {"Afro House","Si sentono le sincopi del basso sotto conga, rim e clap?"},
    {"Disco House","La chitarra corre senza coprire il basso e senza fermarsi?"},
    {"'90s House","L'hook torna uguale e la chiusura cambia?"},
    {"Neo Soul","Gli accordi respirano e le voci si muovono per gradi?"},
    {"Chill","Il silenzio e' voluto o manca qualcuno?"},
    {"Dance Stabs","Gli stab sono un motivo o solo accenti?"},
    {"Techno","Il loop ipnotizza e una cosa alla volta si muove?"},
    {"Electro House","Basso e riff si parlano o si pestano?"},
    {"Latin House","Clave, tumbao, conga e chitarra tirano dalla stessa parte, anche ai bordi delle sezioni?"}};
bool sameSong(const Project& a,const Project& b){
    if(a.tracks.size()!=b.tracks.size()||a.sections.size()!=b.sections.size())return false;
    for(size_t t=0;t<a.tracks.size();++t){if(a.tracks[t].clips.size()!=b.tracks[t].clips.size())return false;for(size_t c=0;c<a.tracks[t].clips.size();++c){const auto& x=a.tracks[t].clips[c].notes;const auto& y=b.tracks[t].clips[c].notes;if(x.size()!=y.size())return false;for(size_t i=0;i<x.size();++i)if(x[i].pitch!=y[i].pitch||x[i].velocity!=y[i].velocity||std::abs(x[i].start-y[i].start)>1e-9||std::abs(x[i].length-y[i].length)>1e-9)return false;}}   // (a file keeps the decimals of a beat, not its last bit)
    return true;
}
struct Round {Project before,direct,winner,second;SongChoice choice;std::uint32_t pressed=0,chosen=0;};
// One press of GENERATE SONG as the window does it: a draft of the open project, the seed, the songs heard so far. Three roads to a song: the
// seed as it was drawn (no choice), the choice, and the winner's seed played again on the same project, which must be the winner.
Round press(const Project& open,std::uint32_t seed,const std::vector<SongPrint>& heard){
    Round r;auto state=open;r.before=songDraft(state);r.pressed=seed;
    r.direct=r.before;generateNewTake(r.direct,Scope::song,0,0,seed);
    r.winner=r.before;r.chosen=composeSong(r.winner,seed,heard,songCandidates,&r.choice);
    auto again=r.before;generateNewTake(again,Scope::song,0,0,r.chosen);if(!sameSong(again,r.winner))throw std::runtime_error("the winner's seed does not write the winner again");
    r.second=r.before;if(r.choice.entries.size()>1)generateNewTake(r.second,Scope::song,0,0,r.choice.entries[1].seed);
    return r;
}
int firstOf(const Project& p,Section type,int from=0){for(int i=from;i<(int)p.sections.size();++i)if(p.sections[(size_t)i].type==type)return i;return -1;}
// the last break of the song and the drop that answers it
std::pair<int,int> lastReturn(const Project& p){int rest=-1,back=-1,open=-1;for(int i=0;i<(int)p.sections.size();++i){const auto t=p.sections[(size_t)i].type;if(t==Section::breakdown)open=i;else if(t==Section::drop&&open>=0){rest=open;back=i;open=-1;}}return {rest,back};}
juce::String bars(const Project& p,int from,int to){return juce::String((int)std::lround(p.sectionStart(from)/4)+1)+"-"+juce::String((int)std::lround((to<(int)p.sections.size()?p.sectionStart(to):p.length())/4));}
void must(const juce::Result& r){if(r.failed())throw std::runtime_error(r.getErrorMessage().toStdString());}
void write(const juce::File& f,const juce::String& s){if(!f.replaceWithText(s))throw std::runtime_error("cannot write "+f.getFullPathName().toStdString());}
struct Options {int genre=-1,rounds=3,songs=6;std::uint32_t seed=1,base=0;bool vocals=false;juce::File project;};
Options read(const juce::StringArray& a,int from){
    Options o;const auto here=juce::File::getCurrentWorkingDirectory();
    for(int i=from;i<a.size();++i){const auto& k=a[i];if(k=="--vocals"){o.vocals=true;continue;}if(i+1>=a.size())throw std::runtime_error("missing value after "+k.toStdString());const auto v=a[++i];
        if(k=="--genre")o.genre=std::clamp(v.getIntValue(),0,numGenres-1);else if(k=="--rounds")o.rounds=std::clamp(v.getIntValue(),1,32);else if(k=="--songs")o.songs=std::clamp(v.getIntValue(),1,64);
        else if(k=="--seed")o.seed=(std::uint32_t)v.getLargeIntValue();else if(k=="--base")o.base=(std::uint32_t)v.getLargeIntValue();else if(k=="--project")o.project=here.getChildFile(v);else throw std::runtime_error("unknown option "+k.toStdString());}
    return o;
}
// ---------------------------------------------------------------- make
void make(const juce::File& folder,const Options& o){
    if(folder.getChildFile("chiave.txt").exists())throw std::runtime_error("this folder already holds a session");
    must(folder.createDirectory());const auto saved=folder.getChildFile("stato");must(saved.createDirectory());
    std::vector<int> genres;if(o.genre>=0||o.project!=juce::File())genres.push_back(std::max(0,o.genre));else for(int g=0;g<numGenres;++g)genres.push_back(g);
    juce::String sheet="giro;stile;ascolto;versione;preferita;battuta;strumento;motivo\n",guide,key="NON APRIRE prima di aver finito la scheda.\ngiro;versione;percorso;seed;punteggio\n",state;juce::Random dice((juce::int64)o.seed*7919+17);int number=0;
    for(int genre:genres){
        Project open;if(o.project!=juce::File())must(loadProject(o.project,open));else open=newProject(genre);if(o.vocals)open.settings.vocalsPresent=true;const int style=normaliseGenre(open.settings.genre);
        std::vector<SongPrint> heard{songPrint(open)};
        for(int k=0;k<o.rounds;++k){
            const std::uint32_t seed=(o.seed*7717u+(std::uint32_t)number*0x9e3779b9u)|1u;const auto r=press(open,seed,heard);const auto name=juce::String(++number).paddedLeft('0',2);
            must(saveProject(r.before,saved.getChildFile("prima-"+name+".fga")));state<<name<<" "<<(juce::int64)seed<<" "<<(juce::int64)r.chosen<<" "<<(k==0?1:0);for(const auto& e:r.choice.entries)state<<" "<<(juce::int64)e.seed;state<<"\n";
            struct Version {const Project* song;juce::String road;std::uint32_t seed;double score;};std::vector<Version> versions;
            const auto offer=[&](const Project& song,const juce::String& road,std::uint32_t s){for(auto& v:versions)if(sameSong(*v.song,song)){v.road<<" = "<<road;return;}versions.push_back({&song,road,s,reviewSong(song).score});};
            offer(r.winner,"scelta",r.chosen);offer(r.direct,"diretta",seed);if(r.choice.entries.size()>1)offer(r.second,"seconda",r.choice.entries[1].seed);
            for(int i=(int)versions.size()-1;i>0;--i)std::swap(versions[(size_t)i],versions[(size_t)dice.nextInt(i+1)]);
            const auto place=folder.getChildFile(name+"-"+juce::File::createLegalFileName(juce::String::fromUTF8(styles[style].name)));must(place.createDirectory());
            guide<<name<<"  "<<styles[style].name<<"\n    "<<styles[style].question<<"\n";
            for(size_t i=0;i<versions.size();++i){const auto letter=juce::String::charToString((juce::juce_wchar)('A'+(int)i));auto song=*versions[i].song;song.name=(name+" "+letter).toStdString();
                const int drop=std::max(0,firstOf(song,Section::drop));const auto [rest,back]=lastReturn(song);
                song.setLoopRegion(song.sectionStart(drop),std::min(song.sectionStart(drop)+32,song.length()));
                must(saveProject(song,place.getChildFile(letter+".fga")));const auto midi=midiFile(song);if(!place.getChildFile(letter+".mid").replaceWithData(midi.data(),midi.size()))throw std::runtime_error("cannot write the MIDI file");
                guide<<"    "<<letter<<"  groove: battute "<<bars(song,drop,drop+1);if(back>=0)guide<<"   break e ritorno: battute "<<bars(song,rest,back+1);guide<<"\n";
                key<<name<<";"<<letter<<";"<<versions[i].road<<";"<<(juce::int64)versions[i].seed<<";"<<juce::String(versions[i].score,3)<<"\n";}
            for(const char* phase:{"groove","ritorno","brano"})sheet<<name<<";"<<styles[style].name<<";"<<phase<<";;;;;\n";
            heard.push_back(r.choice.entries[0].print);if(heard.size()>8)heard.erase(heard.begin());open=r.winner;}}
    sheet=sheet.replace(";versione;preferita;",";preferita;").replace(";;;;;\n",";;;;\n");
    write(folder.getChildFile("scheda.csv"),sheet);write(folder.getChildFile("chiave.txt"),key);write(saved.getChildFile("giri.txt"),state);
    write(folder.getChildFile("leggimi.txt"),juce::String(juce::CharPointer_UTF8(
        "Ascolta sempre con gli stessi suoni e allo stesso volume. Apri A.fga, B.fga e C.fga nell'app: partono gia' in loop sul groove.\n"
        "1. Prima il groove, poi il break con il suo ritorno, alla fine il brano intero per lo sviluppo.\n"
        "2. In scheda.csv scrivi la lettera preferita, oppure pari. Poi la battuta, lo strumento e il motivo.\n"
        "3. Apri chiave.txt solo quando hai finito, oppure usa: fga_song_lab reveal CARTELLA\n"
        "Se le versioni sono meno di tre, due strade hanno dato lo stesso brano.\n\n"))+guide);
    std::cout<<number<<" rounds in "<<folder.getFullPathName()<<"\n";
}
// ---------------------------------------------------------------- replay
int replay(const juce::File& folder){
    const auto saved=folder.getChildFile("stato");juce::StringArray lines;lines.addLines(saved.getChildFile("giri.txt").loadFileAsString());lines.removeEmptyStrings();if(lines.isEmpty())throw std::runtime_error("no session in this folder");
    std::map<juce::String,std::map<juce::String,juce::String>> roads;{juce::StringArray key;key.addLines(folder.getChildFile("chiave.txt").loadFileAsString());for(const auto& l:key){const auto f=juce::StringArray::fromTokens(l,";","");if(f.size()>=4&&f[0]!="giro")for(const auto& road:juce::StringArray::fromTokens(f[2],"=",""))roads[f[0]][road.trim()]=f[1];}}
    std::vector<SongPrint> heard;int wrong=0;
    for(const auto& line:lines){const auto f=juce::StringArray::fromTokens(line," ","");Project before;must(loadProject(saved.getChildFile("prima-"+f[0]+".fga"),before));if(f[3]=="1")heard={songPrint(before)};
        const auto r=press(before,(std::uint32_t)f[1].getLargeIntValue(),heard);bool ok=(std::uint32_t)f[2].getLargeIntValue()==r.chosen;for(size_t i=0;i<r.choice.entries.size()&&4+(int)i<f.size();++i)ok=ok&&(std::uint32_t)f[4+(int)i].getLargeIntValue()==r.choice.entries[i].seed;
        juce::Array<juce::File> places;folder.findChildFiles(places,juce::File::findDirectories,false,f[0]+"-*");
        for(const auto& [road,song]:std::map<juce::String,const Project*>{{"scelta",&r.winner},{"diretta",&r.direct},{"seconda",&r.second}}){Project kept;if(places.isEmpty()||!roads[f[0]].count(road)){ok=false;continue;}must(loadProject(places[0].getChildFile(roads[f[0]][road]+".fga"),kept));ok=ok&&sameSong(kept,*song);}
        if(!ok){++wrong;std::cout<<"round "<<f[0]<<" is not the same\n";}
        heard.push_back(r.choice.entries[0].print);if(heard.size()>8)heard.erase(heard.begin());}
    std::cout<<lines.size()-wrong<<" of "<<lines.size()<<" rounds written again note for note\n";return wrong?1:0;
}
// ---------------------------------------------------------------- reveal
int reveal(const juce::File& folder){
    std::map<juce::String,std::map<juce::String,juce::String>> key;juce::StringArray lines;lines.addLines(folder.getChildFile("chiave.txt").loadFileAsString());for(const auto& l:lines){const auto f=juce::StringArray::fromTokens(l,";","");if(f.size()>=3&&f[0]!="giro")key[f[0]][f[1]]=f[2];}
    std::map<juce::String,std::map<juce::String,int>> votes;int empty=0,all=0;juce::String reasons;lines.clear();lines.addLines(folder.getChildFile("scheda.csv").loadFileAsString());
    for(const auto& l:lines){const auto f=juce::StringArray::fromTokens(l,";","");if(f.size()<4||f[0]=="giro")continue;const auto v=f[3].trim().toUpperCase();if(v.isEmpty()){++empty;continue;}
        const auto id=f[0].paddedLeft('0',2);const bool known=key.count(id)&&key[id].count(v);const auto road=known?key[id][v]:v.startsWith("PAR")?juce::String("pari"):juce::String("non letto");++all;++votes[f[2]][road];++votes["tutti"][road];
        if(f.size()>6&&(f[4]+f[5]+f[6]).trim().isNotEmpty())reasons<<"  "<<id<<" "<<f[1]<<", "<<f[2]<<", "<<road<<": battuta "<<f[4]<<", "<<f[5]<<". "<<f[6]<<"\n";}
    if(empty){std::cout<<"La scheda ha ancora "<<empty<<" righe vuote: la chiave si apre quando e' completa.\n";return 1;}
    for(const auto& [phase,roads]:votes){std::cout<<phase<<"\n";for(const auto& [road,n]:roads)std::cout<<"  "<<road<<": "<<n<<"\n";}
    std::cout<<reasons;return all?0:1;
}
// ---------------------------------------------------------------- calibrate
int calibrate(const Options& o){
    static const char* const traits[SongReview::traits]{"tune","breath","comp","bass","contrast","theme","develop","consonance","topline","pocket","dialogue"};int bad=0;
    for(int g=0;g<numGenres;++g){if(o.genre>=0&&g!=o.genre)continue;std::array<double,SongReview::traits> all{},won{};std::array<int,3> forms{},chosen{};double score=0,best=0,far=0;int n=0,faults=0,apply=0;auto open=newProject(g);if(o.vocals)open.settings.vocalsPresent=true;std::vector<SongPrint> heard;
        for(int k=1;k<=o.songs;++k){const auto r=press(open,(o.base+(std::uint32_t)k)*7717u|1u,heard);
            for(size_t i=0;i<r.choice.entries.size();++i){const auto& e=r.choice.entries[i];++n;score+=e.review.score;++forms[(size_t)e.review.hookForm];for(size_t t=0;t<all.size();++t)all[t]+=e.review.value[t];if(!i){best+=e.review.score;far+=e.novelty;faults+=e.review.faults;++chosen[(size_t)e.review.hookForm];for(size_t t=0;t<won.size();++t)won[t]+=e.review.value[t];}}
            auto applied=r.winner;generate(applied,Scope::song,0,0,0);apply+=sameSong(applied,r.winner);heard.push_back(r.choice.entries[0].print);if(heard.size()>8)heard.erase(heard.begin());open=r.winner;}
        std::cout<<styles[g].name<<": "<<juce::String(score/n,3)<<" -> "<<juce::String(best/o.songs,3)<<", distance "<<juce::String(far/o.songs,2)<<", faults "<<faults<<", APPLY "<<apply<<"/"<<o.songs<<", riff/open/sung "<<forms[0]<<"/"<<forms[1]<<"/"<<forms[2]<<" -> "<<chosen[0]<<"/"<<chosen[1]<<"/"<<chosen[2]<<"\n   ";
        for(size_t t=0;t<all.size();++t)std::cout<<" "<<traits[t]<<" "<<juce::String(all[t]/n,2)<<">"<<juce::String(won[t]/o.songs,2);
        std::cout<<"\n";bad+=apply<o.songs||best/o.songs<=score/n;}
    std::cout<<(bad?"a style fails\n":"every style keeps APPLY and gains from the choice\n");return bad?1:0;
}
}
int main(int argc,char** argv){
    try{
        juce::StringArray a;for(int i=1;i<argc;++i)a.add(juce::String::fromUTF8(argv[i]));const auto here=juce::File::getCurrentWorkingDirectory();
        if(a.size()>=2&&a[0]=="make"){make(here.getChildFile(a[1]),read(a,2));return 0;}
        if(a.size()==2&&a[0]=="replay")return replay(here.getChildFile(a[1]));
        if(a.size()==2&&a[0]=="reveal")return reveal(here.getChildFile(a[1]));
        if(a.size()>=1&&a[0]=="calibrate")return calibrate(read(a,1));
        // the check of the suite: a short session is written, read back and written again note for note; its sheet keeps the key shut until it is filled
        if(a.size()==1&&a[0]=="check"){const auto folder=juce::File::createTempFile("songlab");Options o;o.rounds=2;for(int g:{2,13}){o.genre=g;o.seed=(std::uint32_t)g+5;const auto one=folder.getChildFile(juce::String(g));make(one,o);if(replay(one)!=0||reveal(one)!=1)throw std::runtime_error("the session does not come back");
                auto sheet=one.getChildFile("scheda.csv");write(sheet,sheet.loadFileAsString().replace(";groove;;",";groove;A;").replace(";ritorno;;",";ritorno;pari;").replace(";brano;;",";brano;B;"));if(reveal(one)!=0)throw std::runtime_error("the filled sheet is not read");}
            folder.deleteRecursively();std::cout<<"Song lab checks passed\n";return 0;}
        std::cout<<"fga_song_lab make FOLDER [--genre N] [--project FILE] [--rounds N] [--seed N] [--vocals]\nfga_song_lab replay FOLDER\nfga_song_lab reveal FOLDER\nfga_song_lab calibrate [--songs N] [--base N] [--genre N] [--vocals]\n";return a.isEmpty()?0:2;
    }catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<"\n";return 1;}
}
