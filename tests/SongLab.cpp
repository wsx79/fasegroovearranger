// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
// THE SONG LAB: what GENERATE SONG chooses, heard without knowing which is which. See docs/SONG_LAB.md.
//   make FOLDER [--genre N] [--project FILE] [--rounds N] [--seed N] [--vocals] [--phrase N] [--rival FOLDER|FILE] [--isolated]   the songs of a session, their sheets and their key
//   replay FOLDER        writes the session again from what it saved, compares every note and reads the delivered files back, the previous version's too
//   reveal FOLDER        reads the filled sheets and opens the key
//   calibrate [--songs N] [--base N] [--genre N]   the readings behind the choice, style by style, candidates against winners
#include "../Source/ProjectIO.h"
#include <juce_cryptography/juce_cryptography.h>
#include "../Source/core/SongChoice.h"
#include <algorithm>
#include <iostream>
#include <map>
#include <sstream>
using namespace fga;
namespace {
struct Style {const char* name;const char* question;};
const Style styles[numGenres]{
    {"Piano House","Segui la nota superiore del piano: la seconda frase risponde alla prima anche se il lead entra tardi?"},
    {"Soulful","Confronta il primo e l'ultimo drop: la chitarra lascia spazio al canto o spezza il dialogo?"},
    {"Deep House","Togli il lead: il movimento di basso e accordi basta a sostenere due cicli senza perdere slancio?"},
    {"Gospel","Segui la risoluzione di una voce interna: si distingue dalla linea che dovrebbe cantare la voce?"},
    {"Jackin' House","Basso e chitarra mantengono lo slancio anche nelle pause dei colpi principali?"},
    {"Jackin' Piano","Un riff di due battute resta protagonista quando il lead aggiunge un breve inciso?"},
    {"UK Garage","Confronta lo shuffle dei piatti e il basso: gli anticipi del basso preparano davvero il colpo successivo?"},
    {"Afro House","Rim e conga si scambiano il ruolo di guida tra due frasi o ripetono sempre la stessa distanza?"},
    {"Disco House","La chitarra mantiene il movimento lasciando emergere le sincopi del basso anche nelle battute piu' dense?"},
    {"'90s House","La ripresa del riff si riconosce a orecchio se cambia la chiusura del piano?"},
    {"Neo Soul","Il ritardo di una voce interna contro il basso crea una tensione che si risolve nella battuta successiva?"},
    {"Chill","Segui 16 battute con suoni neutri: una variazione di registro da' direzione alle note lunghe?"},
    {"Dance Stabs","Le pause tra gli stab fanno riconoscere il motivo anche quando la nota superiore resta ferma?"},
    {"Techno","Confronta due cicli da otto battute: il cambio di una sola parte rinnova il movimento senza spezzare il loop?"},
    {"Electro House","La risposta del basso riprende il ritmo del riff oppure ne raddoppia gli accenti nel medesimo registro?"},
    {"Latin House","La chitarra resta coerente con la clave all'ingresso della sezione e lascia udire il tumbao?"}};
// WHERE TWO SONGS DIFFER, by levels: the notes as they are written, the time they are played in, and everything else the exported MIDI file holds
// (sustain, expression, names apart). The same notes at another tempo are not the same song.
juce::String difference(const Project& a,const Project& b){
    if(a.tracks.size()!=b.tracks.size()||a.sections.size()!=b.sections.size())return "forma";
    for(size_t i=0;i<a.sections.size();++i)if(a.sections[i].type!=b.sections[i].type||a.sections[i].bars!=b.sections[i].bars)return "forma";
    for(size_t t=0;t<a.tracks.size();++t){if(a.tracks[t].clips.size()!=b.tracks[t].clips.size())return "note";for(size_t c=0;c<a.tracks[t].clips.size();++c){const auto& x=a.tracks[t].clips[c].notes;const auto& y=b.tracks[t].clips[c].notes;if(x.size()!=y.size())return "note";for(size_t i=0;i<x.size();++i)if(x[i].pitch!=y[i].pitch||x[i].velocity!=y[i].velocity||std::abs(x[i].start-y[i].start)>1e-9||std::abs(x[i].length-y[i].length)>1e-9)return "note";}}   // (a file keeps the decimals of a beat, not its last bit)
    if(std::abs(a.settings.bpm-b.settings.bpm)>1e-9)return "tempo";
    auto x=a,y=b;x.name=y.name="song";return midiFile(x)==midiFile(y)?"":"eventi MIDI";
}
bool sameSong(const Project& a,const Project& b){return difference(a,b).isEmpty();}
// the project the window opens on NEW: the singer, when there is one, has phrases of varied length
Project openAsTheApp(int genre,bool vocals,int phrase){auto p=newProject(genre);p.settings.vocalPhrase=phrase>=0?phrase:4;p.settings.vocalsPresent=vocals;return p;}
juce::String faultsOf(const SongReview& r){
    static const char* const names[SongReview::faultKinds]{"manca l'hook","manca il basso","battuta vuota","note che stridono"};juce::StringArray out;
    for(int f=0;f<SongReview::faultKinds;++f)if(r.fault[(size_t)f])out.add(juce::String(names[f])+(r.cause[(size_t)f]==SongReview::imposed?" (dal progetto)":""));return out.isEmpty()?juce::String("nessuno"):out.joinIntoString(", ");
}
juce::String hookOf(const SongReview& r){return r.hookTrack<0?juce::String("-"):juce::String(r.hookTrack==leadTrack?"lead":r.hookTrack==0?"piano":"chitarra")+" dalla battuta "+juce::String(r.hookBar+1)+" del drop";}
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
juce::String printOf(const void* data,size_t size){return juce::SHA256(data,size).toHexString();}
juce::String midiPrint(const Project& p){const auto m=midiFile(p);return printOf(m.data(),m.size());}
juce::String filePrint(const juce::File& f){juce::MemoryBlock m;return f.loadFileAsData(m)?printOf(m.getData(),m.getSize()):juce::String();}
// THE ENGINE THAT WROTE A SONG: its version, and a print of what it writes on three fixed seeds. Two builds of one version that write different notes are two engines.
const juce::String& engineMark(){
    static const juce::String mark=[]{juce::String all;for(int g:{1,8,13}){auto p=newProject(g);generateNewTake(p,Scope::song,0,0,19791);all<<midiPrint(p);}return juce::String(FGA_LAB_VERSION)+"-"+printOf(all.toRawUTF8(),all.getNumBytesAsUTF8()).substring(0,8);}();return mark;
}
std::vector<juce::StringArray> table(const juce::File& f,const juce::String& by=";"){std::vector<juce::StringArray> out;juce::StringArray l;l.addLines(f.loadFileAsString());for(const auto& x:l)if(x.trim().isNotEmpty())out.push_back(juce::StringArray::fromTokens(x,by,""));return out;}
juce::File placeOf(const juce::File& folder,const juce::String& round){juce::Array<juce::File> places;folder.findChildFiles(places,juce::File::findDirectories,false,round+"-*");return places.isEmpty()?juce::File():places[0];}
bool holds(const juce::String& roads,const juce::String& road){for(const auto& r:juce::StringArray::fromTokens(roads,"=",""))if(r.trim()==road)return true;return false;}
// THE SESSION OF THE PREVIOUS VERSION, as that version left it: the project each round started from, the song it kept, the engine that wrote it. Its files are
// read against the prints it saved, so an altered one is caught before anybody listens.
struct Rival {Project before,song;std::uint32_t pressed=0,seed=0;juce::String engine;};
std::map<juce::String,Rival> readRival(const juce::File& folder){
    std::map<juce::String,Rival> out;const auto saved=folder.getChildFile("stato");std::map<juce::String,std::pair<juce::String,std::uint32_t>> kept;
    for(const auto& f:table(folder.getChildFile("chiave.txt")))if(f.size()>=4&&f[1].isNotEmpty()&&holds(f[2],"scelta"))kept[f[0]]={f[1],(std::uint32_t)f[3].getLargeIntValue()};
    std::map<juce::String,juce::StringArray> prints;for(const auto& f:table(saved.getChildFile("versioni.csv")))if(f.size()>=6)prints[f[0]+f[1]]=f;
    for(const auto& f:table(saved.getChildFile("giri.txt")," ")){if(f.size()<4)continue;const auto id=f[0];if(!kept.count(id))throw std::runtime_error(("the previous session has no song for round "+id).toStdString());
        Rival r;const auto [letter,seed]=kept[id];const auto place=placeOf(folder,id);must(loadProject(saved.getChildFile("prima-"+id+".fga"),r.before));must(loadProject(place.getChildFile(letter+".fga"),r.song));r.pressed=(std::uint32_t)f[1].getLargeIntValue();r.seed=seed;r.engine="sconosciuto";
        if(prints.count(id+letter)){const auto& p=prints[id+letter];r.engine=p[3];if(filePrint(place.getChildFile(letter+".mid"))!=p[5]||filePrint(place.getChildFile(letter+".fga"))!=p[6])throw std::runtime_error(("the previous session was altered: round "+id+", version "+letter).toStdString());}
        out[id]=std::move(r);}
    if(out.empty())throw std::runtime_error("no session in "+folder.getFullPathName().toStdString());return out;
}
// how far apart the songs of one session are: each against the closest of those before it
double varietyOf(const std::vector<SongPrint>& songs){double sum=0;for(size_t i=1;i<songs.size();++i){double near=1;for(size_t k=0;k<i;++k)near=std::min(near,songDistance(songs[k],songs[i]));sum+=near;}return songs.size()>1?sum/double(songs.size()-1):0;}
struct Options {bool isolated=false;int genre=-1,rounds=3,songs=6;std::uint32_t seed=1,base=0;bool vocals=false;int phrase=-1;juce::File project,rival;};
Options read(const juce::StringArray& a,int from){
    Options o;const auto here=juce::File::getCurrentWorkingDirectory();
    for(int i=from;i<a.size();++i){const auto& k=a[i];if(k=="--vocals"){o.vocals=true;continue;}if(k=="--isolated"){o.isolated=true;continue;}if(i+1>=a.size())throw std::runtime_error("missing value after "+k.toStdString());const auto v=a[++i];
        if(k=="--genre")o.genre=std::clamp(v.getIntValue(),0,numGenres-1);else if(k=="--rounds")o.rounds=std::clamp(v.getIntValue(),1,32);else if(k=="--songs")o.songs=std::clamp(v.getIntValue(),1,64);
        else if(k=="--seed")o.seed=(std::uint32_t)v.getLargeIntValue();else if(k=="--base")o.base=(std::uint32_t)v.getLargeIntValue();else if(k=="--phrase")o.phrase=std::clamp(v.getIntValue(),0,4);else if(k=="--rival")o.rival=here.getChildFile(v);else if(k=="--project")o.project=here.getChildFile(v);else throw std::runtime_error("unknown option "+k.toStdString());}
    return o;
}
// ---------------------------------------------------------------- make
void make(const juce::File& folder,const Options& o){
    if(folder.getChildFile("chiave.txt").exists())throw std::runtime_error("this folder already holds a session");
    must(folder.createDirectory());const auto saved=folder.getChildFile("stato");must(saved.createDirectory());
    std::vector<int> genres;if(o.genre>=0||o.project!=juce::File())genres.push_back(std::max(0,o.genre));else for(int g=0;g<numGenres;++g)genres.push_back(g);
    std::map<juce::String,std::uint32_t> rivals;std::map<juce::String,Rival> past;
    if(o.rival!=juce::File()&&o.rival.isDirectory())past=readRival(o.rival);else if(o.rival!=juce::File()){juce::StringArray l;l.addLines(o.rival.loadFileAsString());for(const auto& x:l){const auto f=juce::StringArray::fromTokens(x," ","");if(f.size()>=2)rivals[f[0].paddedLeft('0',2)]=(std::uint32_t)f[1].getLargeIntValue();}}
    juce::String sheet="giro;stile;ascolto;preferita;battuta;strumento;motivo\n",work="giro;stile;versione;battute da riscrivere;minuti\n",prints="giro;versione;percorso;motore;seed;midi;progetto\n",variety="stile;scelta;precedente\n",guide,seen="giro;posto;seed;punteggio;novita';hook;prima battuta libera del lead;note del lead nel drop;difetti\n",key="NON APRIRE prima di aver finito la scheda.\ngiro;versione;percorso;seed;punteggio\n",state;juce::Random dice((juce::int64)o.seed*7919+17);int number=0;
    for(int genre:genres){
        Project open;if(o.project!=juce::File())must(loadProject(o.project,open));else open=openAsTheApp(genre,o.vocals,o.phrase);if(o.vocals)open.settings.vocalsPresent=true;if(o.phrase>=0)open.settings.vocalPhrase=o.phrase;const int style=normaliseGenre(open.settings.genre);
        std::vector<SongPrint> heard,mine,theirs;rememberOpenSong(heard,open);const auto start=open;const auto known=heard;
        for(int k=0;k<o.rounds;++k){
            const std::uint32_t seed=(o.seed*7717u+(std::uint32_t)number*0x9e3779b9u)|1u;const auto name=juce::String(++number).paddedLeft('0',2);const Rival* rival=nullptr;
            if(!past.empty()){if(!past.count(name)||past[name].pressed!=seed||past[name].before.settings.genre!=open.settings.genre)throw std::runtime_error(("the previous session is not the same one: round "+name+" (same --seed, --genre and --rounds are needed)").toStdString());rival=&past[name];}
            // ISOLATED: the same project and the same songs heard before, so that only the change speaks. Against a previous session they are the ones it had there.
            if(o.isolated){if(rival){open=rival->before;if(k==0){heard.clear();rememberOpenSong(heard,open);}}else{open=start;heard=known;}}
            const auto r=press(open,seed,heard);
            must(saveProject(r.before,saved.getChildFile("prima-"+name+".fga")));state<<name<<" "<<(juce::int64)seed<<" "<<(juce::int64)r.chosen<<" "<<(k==0||(o.isolated&&!rival)?1:0);for(const auto& e:r.choice.entries)state<<" "<<(juce::int64)e.seed;state<<"\n";
            struct Version {const Project* song;juce::String road;std::uint32_t seed;double score;juce::String engine=engineMark();};std::vector<Version> versions;
            const auto offer=[&](const Project& song,const juce::String& road,std::uint32_t s){for(auto& v:versions)if(sameSong(*v.song,song)){v.road<<" = "<<road;return;}versions.push_back({&song,road,s,reviewSong(song).score});};
            auto older=rival?rival->song:r.before;const bool duel=rival||rivals.count(name)>0;if(duel&&!rival)generateNewTake(older,Scope::song,0,0,rivals[name]);   // against another version of the choice, only where the two keep different songs
            offer(r.winner,"scelta",r.chosen);if(!duel)offer(r.direct,"diretta",seed);if(!duel&&r.choice.entries.size()>1)offer(r.second,"seconda",r.choice.entries[1].seed);
            if(duel){const size_t before=versions.size();offer(older,"precedente",rival?rival->seed:rivals[name]);if(rival&&versions.size()>before)versions.back().engine=rival->engine;}
            if(rival){must(saveProject(rival->before,saved.getChildFile("prima-precedente-"+name+".fga")));must(saveProject(rival->song,saved.getChildFile("precedente-"+name+".fga")));theirs.push_back(songPrint(rival->song));}mine.push_back(r.choice.entries[0].print);
            for(size_t i=0;i<r.choice.entries.size();++i){const auto& e=r.choice.entries[i];seen<<name<<";"<<(int)i+1<<";"<<(juce::int64)e.seed<<";"<<juce::String(e.review.score,4)<<";"<<juce::String(e.novelty,4)<<";"<<hookOf(e.review)<<";"<<(e.review.leadRoom<0?juce::String("-"):juce::String(e.review.leadRoom+1))<<";"<<e.review.leadNotes<<";"<<faultsOf(e.review)<<"\n";}
            if(!r.choice.clean){key<<name<<";;nessuna delle sei era senza difetti: tenuta la meno difettosa;;\n";std::cout<<"round "<<name<<": every version had a fault\n";}
            if(!duel||versions.size()>1){
            for(int i=(int)versions.size()-1;i>0;--i)std::swap(versions[(size_t)i],versions[(size_t)dice.nextInt(i+1)]);
            const auto place=folder.getChildFile(name+"-"+juce::File::createLegalFileName(juce::String::fromUTF8(styles[style].name)));must(place.createDirectory());
            guide<<name<<"  "<<styles[style].name<<"\n    "<<styles[style].question<<"\n";
            for(size_t i=0;i<versions.size();++i){const auto letter=juce::String::charToString((juce::juce_wchar)('A'+(int)i));auto song=*versions[i].song;song.name=(name+" "+letter).toStdString();
                const int drop=std::max(0,firstOf(song,Section::drop));const auto [rest,back]=lastReturn(song);
                song.setLoopRegion(song.sectionStart(drop),std::min(song.sectionStart(drop)+32,song.length()));
                must(saveProject(song,place.getChildFile(letter+".fga")));const auto midi=midiFile(song);if(!place.getChildFile(letter+".mid").replaceWithData(midi.data(),midi.size()))throw std::runtime_error("cannot write the MIDI file");
                prints<<name<<";"<<letter<<";"<<versions[i].road<<";"<<versions[i].engine<<";"<<(juce::int64)versions[i].seed<<";"<<filePrint(place.getChildFile(letter+".mid"))<<";"<<filePrint(place.getChildFile(letter+".fga"))<<"\n";work<<name<<";"<<styles[style].name<<";"<<letter<<";;\n";
                guide<<"    "<<letter<<"  groove: battute "<<bars(song,drop,drop+1);if(back>=0)guide<<"   break e ritorno: battute "<<bars(song,rest,back+1);guide<<"\n";
                key<<name<<";"<<letter<<";"<<versions[i].road<<";"<<(juce::int64)versions[i].seed<<";"<<juce::String(versions[i].score,3)<<"\n";}
            for(const char* phase:{"groove","ritorno","brano"})sheet<<name<<";"<<styles[style].name<<";"<<phase<<";;;;\n";}
            // IN THE STUDIO each version goes on from its own song; isolated, both go on from the previous version's
            rememberSong(heard,o.isolated&&rival?theirs.back():r.choice.entries[0].print);open=r.winner;}
        if(!o.isolated&&mine.size()>1)variety<<styles[style].name<<";"<<juce::String(varietyOf(mine),3)<<";"<<(theirs.empty()?juce::String("-"):juce::String(varietyOf(theirs),3))<<"\n";}
    write(saved.getChildFile("sessione.txt"),juce::String("motore ")+engineMark()+"\nmodo "+(o.isolated?"isolati":"studio")+"\n");write(saved.getChildFile("versioni.csv"),prints);write(folder.getChildFile("lavoro.csv"),work);if(!o.isolated)write(saved.getChildFile("varieta.csv"),variety);
    write(saved.getChildFile("candidati.csv"),seen);
    write(folder.getChildFile("scheda.csv"),sheet);write(folder.getChildFile("chiave.txt"),key);write(saved.getChildFile("giri.txt"),state);
    write(folder.getChildFile("leggimi.txt"),juce::String(juce::CharPointer_UTF8(
        "Ascolta sempre con gli stessi suoni e allo stesso volume. Apri A.fga, B.fga e C.fga nell'app: partono gia' in loop sul groove.\n"
        "1. Prima il groove, poi il break con il suo ritorno, alla fine il brano intero per lo sviluppo.\n"
        "2. In scheda.csv scrivi la lettera preferita, oppure pari. Poi la battuta, lo strumento e il motivo.\n"
        "3. In lavoro.csv, per OGNI versione (anche quella scartata e anche nei pareggi), scrivi quante battute hai riscritto e quanti minuti veri ci hai messo per avere una base utilizzabile. Scrivi 0 solo se non c'era niente da fare; se non hai misurato lascia vuoto.\n"
        "4. Apri chiave.txt solo quando hai finito, oppure usa: fga_song_lab reveal CARTELLA\n"
        "Se le versioni sono poche, due strade hanno dato lo stesso brano.\n\n"))+guide);
    std::cout<<number<<" rounds in "<<folder.getFullPathName()<<"\n";
}
// ---------------------------------------------------------------- replay
int replay(const juce::File& folder){
    const auto saved=folder.getChildFile("stato");juce::StringArray lines;lines.addLines(saved.getChildFile("giri.txt").loadFileAsString());lines.removeEmptyStrings();if(lines.isEmpty())throw std::runtime_error("no session in this folder");
    std::map<juce::String,std::map<juce::String,juce::String>> roads;for(const auto& f:table(folder.getChildFile("chiave.txt")))if(f.size()>=4&&f[0]!="giro"&&f[1].isNotEmpty())for(const auto& road:juce::StringArray::fromTokens(f[2],"=",""))roads[f[0]][road.trim()]=f[1];
    std::map<juce::String,std::vector<juce::StringArray>> prints;for(const auto& f:table(saved.getChildFile("versioni.csv")))if(f.size()>=7&&f[0]!="giro")prints[f[0]].push_back(f);
    const bool isolated=saved.getChildFile("sessione.txt").loadFileAsString().contains("modo isolati");std::vector<SongPrint> heard;int wrong=0,files=0;
    for(const auto& line:lines){const auto f=juce::StringArray::fromTokens(line," ","");Project before;must(loadProject(saved.getChildFile("prima-"+f[0]+".fga"),before));if(f[3]=="1"){heard.clear();rememberOpenSong(heard,before);}
        const auto r=press(before,(std::uint32_t)f[1].getLargeIntValue(),heard);juce::StringArray why;bool same=(std::uint32_t)f[2].getLargeIntValue()==r.chosen;for(size_t i=0;i<r.choice.entries.size()&&4+(int)i<f.size();++i)same=same&&(std::uint32_t)f[4+(int)i].getLargeIntValue()==r.choice.entries[i].seed;
        if(!same)why.add("scelta o ordine");
        const auto place=placeOf(folder,f[0]);const auto against=[&](const juce::String& road,const Project& song){if(!roads[f[0]].count(road))return;Project kept;const auto file=place.getChildFile(roads[f[0]][road]+".fga");if(place==juce::File()||loadProject(file,kept).failed()){why.add(road+": manca il progetto");return;}const auto level=difference(kept,song);if(level.isNotEmpty())why.add(road+": "+level);};
        against("scelta",r.winner);against("diretta",r.direct);against("seconda",r.second);
        // THE PREVIOUS VERSION: the song it left us, note for note. It is written again only when the engine that wrote it is this one
        const auto past=saved.getChildFile("precedente-"+f[0]+".fga");Project theirs;if(past.existsAsFile()){must(loadProject(past,theirs));against("precedente",theirs);}
        for(const auto& v:prints[f[0]]){++files;const auto mid=place.getChildFile(v[1]+".mid"),fga=place.getChildFile(v[1]+".fga");
            if(filePrint(mid)!=v[5])why.add(v[2]+": il file "+v[1]+".mid non e' quello consegnato");
            if(filePrint(fga)!=v[6])why.add(v[2]+": il file "+v[1]+".fga non e' quello consegnato");
            else{Project kept;if(loadProject(fga,kept).failed()||midiPrint(kept)!=v[5])why.add(v[2]+": il progetto e il suo MIDI non dicono le stesse note");}
            if(!holds(v[2],"precedente"))continue;
            if(v[3]!=engineMark()){std::cout<<"round "<<f[0]<<": precedente scritta dal motore "<<v[3]<<", controllata sulle impronte\n";continue;}
            Project start;const auto first=saved.getChildFile("prima-precedente-"+f[0]+".fga");must(loadProject(first.existsAsFile()?first:saved.getChildFile("prima-"+f[0]+".fga"),start));generateNewTake(start,Scope::song,0,0,(std::uint32_t)v[4].getLargeIntValue());against("precedente",start);}
        if(!why.isEmpty()){++wrong;std::cout<<"round "<<f[0]<<" is not the same: "<<why.joinIntoString("; ")<<"\n";}
        rememberSong(heard,isolated&&past.existsAsFile()?songPrint(theirs):r.choice.entries[0].print);}
    std::cout<<lines.size()-wrong<<" of "<<lines.size()<<" rounds written again note for note, "<<(prints.empty()?juce::String("the delivered files have no prints (an older session)"):juce::String(files)+" delivered versions read back")<<"\n";return wrong?1:0;
}
// ---------------------------------------------------------------- reveal
// The sheet is read whole before the key speaks: every round needs its three answers, once each, with a letter that round has, or "pari".
// THE WORK is another sheet, one row a version: an empty field is a measure nobody took and never a zero. Two versions are compared only where both
// were measured, song by song, and the ties are counted apart.
struct Measure {bool there=false;double value=0;};
bool readMeasure(const juce::String& text,Measure& m){const auto t=text.trim().replaceCharacter(',','.');if(t.isEmpty())return true;if(!t.containsOnly("0123456789.")||t.indexOfChar('.')!=t.lastIndexOfChar('.')||!t.containsAnyOf("0123456789"))return false;m={true,t.getDoubleValue()};return true;}
juce::String signedText(double x){return (x>0?"+":"")+juce::String(x,1);}
int reveal(const juce::File& folder){
    std::map<juce::String,std::map<juce::String,juce::String>> key;juce::StringArray lines;lines.addLines(folder.getChildFile("chiave.txt").loadFileAsString());for(const auto& l:lines){const auto f=juce::StringArray::fromTokens(l,";","");if(f.size()>=4&&f[0]!="giro"&&f[1].isNotEmpty())key[f[0]][f[1]]=f[2];}
    lines.clear();lines.addLines(folder.getChildFile("scheda.csv").loadFileAsString());if(key.empty()||lines.isEmpty())throw std::runtime_error("no session in this folder");
    const juce::String comma=lines[0].containsChar(';')?";":lines[0].containsChar('\t')?"\t":",";juce::StringArray wrong,phases{"groove","ritorno","brano"};
    std::map<juce::String,std::map<juce::String,juce::String>> given;std::map<juce::String,std::map<juce::String,std::map<juce::String,int>>> votes;juce::String reasons;
    for(int i=1;i<lines.size();++i){auto f=juce::StringArray::fromTokens(lines[i],comma,"\"");for(auto& x:f)x=x.unquoted().trim();const auto row="riga "+juce::String(i+1);if(f.joinIntoString("").isEmpty())continue;if(f.size()<4){wrong.add(row+": mancano dei campi");continue;}
        const auto id=f[0].paddedLeft('0',2),phase=f[2].toLowerCase(),v=f[3].toUpperCase();if(!key.count(id)){wrong.add(row+": il giro "+f[0]+" non esiste");continue;}if(!phases.contains(phase)){wrong.add(row+": l'ascolto deve essere groove, ritorno o brano");continue;}
        if(given[id].count(phase)){wrong.add(row+": il giro "+id+" ha gia' una risposta per "+phase);continue;}given[id][phase]=v;
        if(v.isEmpty()){wrong.add(row+": manca la preferenza");continue;}if(v!="PARI"&&!key[id].count(v)){wrong.add(row+": "+f[3]+" non e' una versione del giro "+id);continue;}
        const auto road=v=="PARI"?juce::String("pari"):key[id][v];++votes[f[1]][phase][road];++votes["Tutti gli stili"][phase][road];
        if(f.size()>6&&(f[4]+f[5]+f[6]).isNotEmpty())reasons<<"  "<<id<<" "<<f[1]<<", "<<phase<<", "<<road<<": battuta "<<f[4]<<", "<<f[5]<<". "<<f[6]<<"\n";}
    for(const auto& [id,roads]:key)for(const auto& phase:phases)if(!given[id].count(phase))wrong.add("giro "+id+": manca la riga "+phase);
    std::map<juce::String,std::map<juce::String,std::array<Measure,2>>> work;const auto measured=folder.getChildFile("lavoro.csv");
    if(measured.existsAsFile()){juce::StringArray rows;rows.addLines(measured.loadFileAsString());const juce::String by=rows[0].containsChar(';')?";":rows[0].containsChar('\t')?"\t":",";
        for(int i=1;i<rows.size();++i){auto f=juce::StringArray::fromTokens(rows[i],by,"\"");for(auto& x:f)x=x.unquoted().trim();if(f.joinIntoString("").isEmpty())continue;const auto row="lavoro.csv, riga "+juce::String(i+1);if(f.size()<3){wrong.add(row+": mancano dei campi");continue;}
            const auto id=f[0].paddedLeft('0',2),letter=f[2].toUpperCase();if(!key.count(id)||!key[id].count(letter)){wrong.add(row+": il giro "+f[0]+" non ha la versione "+f[2]);continue;}if(work[id].count(letter)){wrong.add(row+": la versione "+letter+" del giro "+id+" e' gia' misurata");continue;}
            auto& w=work[id][letter];for(int k=0;k<2;++k)if(f.size()>3+k&&!readMeasure(f[3+k],w[(size_t)k]))wrong.add(row+": \""+f[3+k]+"\" non e' un numero");}}
    if(!wrong.isEmpty()){std::cout<<"La chiave resta chiusa, la scheda va completata:\n  "<<wrong.joinIntoString("\n  ")<<"\n";return 1;}
    for(const auto& [style,byPhase]:votes){std::cout<<style<<"\n";for(const auto& phase:phases)if(byPhase.count(phase)){std::cout<<"  "<<phase<<":";for(const auto& [road,n]:byPhase.at(phase))std::cout<<"  "<<road<<" "<<n;std::cout<<"\n";}}
    const auto saved=folder.getChildFile("stato");const bool isolated=saved.getChildFile("sessione.txt").loadFileAsString().contains("modo isolati");
    std::cout<<(isolated?"Giri isolati: stesso progetto e stessi brani precedenti, conta solo la modifica\n":"Sessione in studio: ogni versione prosegue dal suo brano, la cronologia fa parte del risultato\n");
    if(!measured.existsAsFile())std::cout<<"Lavoro: questa sessione non ha lavoro.csv, i minuti non si possono confrontare\n";
    else{std::map<juce::String,juce::String> styleOf;for(int i=1;i<lines.size();++i){auto f=juce::StringArray::fromTokens(lines[i],comma,"\"");if(f.size()>1)styleOf[f[0].unquoted().trim().paddedLeft('0',2)]=f[1].unquoted().trim();}
        // the choice against each of the others, in the same round: how many bars and minutes the other one asks for beyond it
        struct Sum {int pairs=0,complete=0;double bars=0,minutes=0;};std::map<juce::String,std::map<juce::String,std::array<Sum,2>>> sums;
        for(const auto& [id,letters]:key){juce::String mine;for(const auto& [letter,road]:letters)if(holds(road,"scelta"))mine=letter;if(mine.isEmpty())continue;const bool tie=given[id]["brano"]=="PARI";
            for(const char* other:{"precedente","diretta","seconda"})for(const auto& [letter,road]:letters)if(letter!=mine&&holds(road,other))for(const auto& style:{styleOf[id],juce::String("Tutti gli stili")}){auto& x=sums[other][style][tie?1:0];++x.pairs;const auto a=work[id][mine],b=work[id][letter];if(!a[0].there||!a[1].there||!b[0].there||!b[1].there)continue;++x.complete;x.bars+=b[0].value-a[0].value;x.minutes+=b[1].value-a[1].value;}}
        for(const auto& [other,byStyle]:sums){std::cout<<"Lavoro in piu' chiesto da \""<<other<<"\" rispetto a \"scelta\" (con il meno: ne chiede di meno)\n";
            for(const auto& [style,both]:byStyle)for(size_t tie=0;tie<2;++tie){const auto& x=both[tie];if(!x.pairs)continue;std::cout<<"  "<<style<<(tie?", nei pareggi":"")<<": casi completi "<<x.complete<<" su "<<x.pairs;if(x.complete)std::cout<<", in media "<<signedText(x.bars/x.complete)<<" battute e "<<signedText(x.minutes/x.complete)<<" minuti a brano";std::cout<<"\n";}}}
    if(const auto apart=table(saved.getChildFile("varieta.csv"));apart.size()>1){std::cout<<"Varieta' dei brani tenuti, uno dopo l'altro (0 identici, 1 niente in comune)\n";for(size_t i=1;i<apart.size();++i)if(apart[i].size()>2)std::cout<<"  "<<apart[i][0]<<": scelta "<<apart[i][1]<<(apart[i][2]=="-"?juce::String():", precedente "+apart[i][2])<<"\n";}
    std::cout<<reasons;return 0;
}
// ---------------------------------------------------------------- calibrate
int calibrate(const Options& o){
    static const char* const traits[SongReview::traits]{"tune","breath","comp","bass","contrast","theme","develop","consonance","topline","pocket","dialogue"};int bad=0;
    for(int g=0;g<numGenres;++g){if(o.genre>=0&&g!=o.genre)continue;std::array<double,SongReview::traits> all{},won{};std::array<int,3> forms{},chosen{};double score=0,best=0,far=0;int n=0,faults=0,apply=0,stuck=0,noHook=0;auto open=openAsTheApp(g,o.vocals,o.phrase);std::vector<SongPrint> heard;rememberOpenSong(heard,open);
        for(int k=1;k<=o.songs;++k){const auto r=press(open,(o.base+(std::uint32_t)k)*7717u|1u,heard);
            stuck+=r.choice.clean==0;for(size_t i=0;i<r.choice.entries.size();++i){const auto& e=r.choice.entries[i];++n;noHook+=e.review.fault[SongReview::noHook];score+=e.review.score;++forms[(size_t)e.review.hookForm];for(size_t t=0;t<all.size();++t)all[t]+=e.review.value[t];if(!i){best+=e.review.score;far+=e.novelty;faults+=e.review.faults;++chosen[(size_t)e.review.hookForm];for(size_t t=0;t<won.size();++t)won[t]+=e.review.value[t];}}
            auto applied=r.winner;generate(applied,Scope::song,0,0,0);apply+=sameSong(applied,r.winner);rememberSong(heard,r.choice.entries[0].print);open=r.winner;}
        std::cout<<styles[g].name<<": "<<juce::String(score/n,3)<<" -> "<<juce::String(best/o.songs,3)<<", distance "<<juce::String(far/o.songs,2)<<", faults "<<faults<<", without a hook "<<noHook<<"/"<<n<<", no clean version "<<stuck<<", APPLY "<<apply<<"/"<<o.songs<<", riff/open/sung "<<forms[0]<<"/"<<forms[1]<<"/"<<forms[2]<<" -> "<<chosen[0]<<"/"<<chosen[1]<<"/"<<chosen[2]<<"\n   ";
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
        if(a.size()==1&&a[0]=="check"){const auto folder=juce::File::createTempFile("songlab");Options o;o.rounds=2;const auto need=[](bool b,const char* why){if(!b)throw std::runtime_error(why);};
            // the same notes at another tempo, or with another bend, are told apart
            {auto x=newProject(1);generateNewTake(x,Scope::song,0,0,19791);auto y=x;y.settings.bpm+=5;need(difference(x,x).isEmpty()&&difference(x,y)=="tempo","another tempo is another song");auto w=x;auto& lane=w.tracks[1].clips[0].expression[2];lane.enabled=true;lane.points={{0,.5},{1,.9}};need(difference(x,w)=="eventi MIDI","another bend is another file");auto z=x;z.tracks[0].clips[0].notes[0].velocity^=1;need(difference(x,z)=="note","another note is another song");}
            for(int g:{2,13}){o.genre=g;o.seed=(std::uint32_t)g+5;o.vocals=g==2;const auto one=folder.getChildFile(juce::String(g));make(one,o);need(replay(one)==0&&reveal(one)==1,"the session comes back and an empty sheet keeps the key shut");
                auto sheet=one.getChildFile("scheda.csv");const auto full=sheet.loadFileAsString().replace(";groove;;",";groove;A;").replace(";ritorno;;",";ritorno;pari;").replace(";brano;;",";brano;a;");
                write(sheet,full);need(reveal(one)==0,"the filled sheet is read");write(sheet,full.replaceFirstOccurrenceOf(";groove;A;",";groove;Z;"));need(reveal(one)==1,"a letter that is not there is refused");
                juce::StringArray rows;rows.addLines(full);rows.remove(2);write(sheet,rows.joinIntoString("\n"));need(reveal(one)==1,"a missing row is refused");rows.add("01;x");write(sheet,rows.joinIntoString("\n"));need(reveal(one)==1,"a short row is refused");
                write(sheet,full+full.fromFirstOccurrenceOf("\n",false,false));need(reveal(one)==1,"a repeated answer is refused");}
            // THE PREVIOUS VERSION: the session above, with its runner-up in the place of its choice, stands for another version of the choice
            {const auto old=folder.getChildFile("13");for(const auto& f:{old.getChildFile("chiave.txt"),old.getChildFile("stato/versioni.csv")})write(f,f.loadFileAsString().replace("scelta","x@x").replace("seconda","scelta").replace("x@x","seconda"));
                o.genre=13;o.seed=18;o.vocals=false;o.rival=old;
                for(bool alone:{true,false}){o.isolated=alone;const auto duel=folder.getChildFile(alone?"isolati":"studio");make(duel,o);need(replay(duel)==0,"the previous version is read back with the rest");
                    std::pair<juce::String,juce::String> song;for(const auto& f:table(duel.getChildFile("stato/versioni.csv")))if(f.size()>6&&holds(f[2],"precedente"))song={f[0],f[1]};need(song.first.isNotEmpty(),"two versions keep different songs");
                    if(alone){for(const auto& f:table(duel.getChildFile("stato/giri.txt")," ")){Project a,b;must(loadProject(duel.getChildFile("stato/prima-"+f[0]+".fga"),a));must(loadProject(old.getChildFile("stato/prima-"+f[0]+".fga"),b));need(sameSong(a,b),"isolated rounds start from the same project");}need(!duel.getChildFile("stato/varieta.csv").exists(),"isolated rounds say nothing of the variety");}
                    else need(table(duel.getChildFile("stato/varieta.csv")).size()==2,"the studio session compares the variety");
                    // one byte of the previous MIDI file, then one note of its project
                    const auto place=placeOf(duel,song.first);const auto mid=place.getChildFile(song.second+".mid"),fga=place.getChildFile(song.second+".fga");juce::MemoryBlock whole;need(mid.loadFileAsData(whole),"the MIDI file is there");auto bent=whole;bent[bent.getSize()/2]=(char)(bent[bent.getSize()/2]^1);need(mid.replaceWithData(bent.getData(),bent.getSize())&&replay(duel)==1,"an altered previous MIDI file is caught");need(mid.replaceWithData(whole.getData(),whole.getSize()),"written back");
                    if(alone){juce::MemoryBlock kept;need(fga.loadFileAsData(kept),"the project is there");Project p;must(loadProject(fga,p));for(auto& c:p.tracks[1].clips)if(!c.notes.empty()){c.notes[0].velocity^=1;break;}must(saveProject(p,fga));need(replay(duel)==1,"an altered previous project is caught");need(fga.replaceWithData(kept.getData(),kept.getSize())&&replay(duel)==0,"and the session is whole again");
                        // THE WORK: an empty field is not a zero, a wrong one keeps the key shut
                        const auto sheet=duel.getChildFile("scheda.csv"),work=duel.getChildFile("lavoro.csv");write(sheet,sheet.loadFileAsString().replace(";groove;;",";groove;A;").replace(";ritorno;;",";ritorno;pari;").replace(";brano;;",";brano;b;"));const auto blank=work.loadFileAsString();need(reveal(duel)==0,"work nobody measured keeps nothing shut");
                        const auto told=[&]{std::ostringstream heard;auto* out=std::cout.rdbuf(heard.rdbuf());const int code=reveal(duel);std::cout.rdbuf(out);return std::make_pair(code,juce::String::fromUTF8(heard.str().c_str()));};need(told().second.contains("casi completi 0 su"),"no complete case");
                        juce::StringArray rows;rows.addLines(blank);rows.removeEmptyStrings();auto filled=rows;filled.set(1,rows[1].upToFirstOccurrenceOf(";;",false,false)+";4;10");filled.set(2,rows[2].upToFirstOccurrenceOf(";;",false,false)+";0;");write(work,filled.joinIntoString("\n"));need(told().second.contains("casi completi 0 su"),"a missing number is not a zero");
                        filled.set(2,rows[2].upToFirstOccurrenceOf(";;",false,false)+";0;2,5");write(work,filled.joinIntoString("\n"));const auto full=told();need(full.first==0&&full.second.contains("casi completi 1 su")&&(full.second.contains("+4.0 battute e +7.5 minuti")||full.second.contains("-4.0 battute e -7.5 minuti")),"a measured pair is compared song by song");
                        filled.set(2,rows[2].upToFirstOccurrenceOf(";;",false,false)+";tanto;2");write(work,filled.joinIntoString("\n"));need(told().first==1,"a word is not a measure");}}
                // a previous session whose file was touched is refused before anybody listens
                juce::StringArray chosen;for(const auto& f:table(old.getChildFile("stato/versioni.csv")))if(f.size()>6&&holds(f[2],"scelta"))chosen=f;const auto touched=placeOf(old,chosen[0]).getChildFile(chosen[1]+".mid");touched.appendText("x");bool refused=false;try{make(folder.getChildFile("alterata"),o);}catch(const std::exception&){refused=true;}need(refused,"an altered previous session is refused");}
            folder.deleteRecursively();std::cout<<"Song lab checks passed\n";return 0;}
        std::cout<<"fga_song_lab make FOLDER [--genre N] [--project FILE] [--rounds N] [--seed N] [--vocals] [--phrase 0-4] [--rival FOLDER|FILE] [--isolated]\nfga_song_lab replay FOLDER\nfga_song_lab reveal FOLDER\nfga_song_lab calibrate [--songs N] [--base N] [--genre N] [--vocals] [--phrase 0-4]\n";return a.isEmpty()?0:2;
    }catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<"\n";return 1;}
}
