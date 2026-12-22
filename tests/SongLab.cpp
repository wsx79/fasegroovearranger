// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
// THE SONG LAB: what GENERATE SONG chooses, heard without knowing which is which. See docs/SONG_LAB.md.
//   make FOLDER [--genre N] [--project FILE] [--rounds N] [--seed N] [--vocals] [--phrase N] [--rival FILE]   the songs of a session, their sheet and their key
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
    {"Piano House","La seconda frase conserva il profilo del riff o introduce un inciso che sembra di un altro brano?"},
    {"Soulful","Le note interne del Rhodes si risolvono lasciando alla chitarra una vera risposta? Riprova con e senza voce."},
    {"Deep House","Nel drop finale il cambio di accordo crea attesa senza interrompere il basso?"},
    {"Gospel","Le sospensioni interne si risolvono con chiarezza mentre la linea superiore si muove?"},
    {"Jackin' House","Lo swing comune lascia a basso e chitarra appoggi complementari o li rende troppo simili?"},
    {"Jackin' Piano","L'alternanza di staccati e tenute cambia l'intenzione della frase senza diventare prevedibile?"},
    {"UK Garage","Lead e charleston tengono lo stesso passo senza cancellare il contrasto con il basso?"},
    {"Afro House","Rim, conga e clap creano un dialogo riconoscibile che sostiene le sincopi del basso anche nel secondo drop?"},
    {"Disco House","La chitarra tiene il movimento del drop e lascia respirare il basso, o riempie anche pause utili?"},
    {"'90s House","La risposta del piano resta riconoscibile al secondo ascolto senza dipendere dallo stesso voicing?"},
    {"Neo Soul","Il ritardo delle voci interne si risolve a tempo con il basso, anche quando il battere e' poco marcato?"},
    {"Chill","Il cambio armonico e le note tenute sostengono una frase di 16 battute anche con un suono neutro?"},
    {"Dance Stabs","Gli accenti di risposta cambiano la direzione del motivo o aggiungono soltanto altri attacchi?"},
    {"Techno","Confronta due cicli di otto battute: si sente uno sviluppo senza perdere la ripetizione di basso e shaker?"},
    {"Electro House","Quando il basso risponde al riff dopo 16 battute, il rientro e' piu' netto o si apre un vuoto involontario?"},
    {"Latin House","La chitarra conserva la relazione con la clave all'ingresso della sezione senza coprire tumbao e montuno?"}};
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
struct Options {int genre=-1,rounds=3,songs=6;std::uint32_t seed=1,base=0;bool vocals=false;int phrase=-1;juce::File project,rival;};
Options read(const juce::StringArray& a,int from){
    Options o;const auto here=juce::File::getCurrentWorkingDirectory();
    for(int i=from;i<a.size();++i){const auto& k=a[i];if(k=="--vocals"){o.vocals=true;continue;}if(i+1>=a.size())throw std::runtime_error("missing value after "+k.toStdString());const auto v=a[++i];
        if(k=="--genre")o.genre=std::clamp(v.getIntValue(),0,numGenres-1);else if(k=="--rounds")o.rounds=std::clamp(v.getIntValue(),1,32);else if(k=="--songs")o.songs=std::clamp(v.getIntValue(),1,64);
        else if(k=="--seed")o.seed=(std::uint32_t)v.getLargeIntValue();else if(k=="--base")o.base=(std::uint32_t)v.getLargeIntValue();else if(k=="--phrase")o.phrase=std::clamp(v.getIntValue(),0,4);else if(k=="--rival")o.rival=here.getChildFile(v);else if(k=="--project")o.project=here.getChildFile(v);else throw std::runtime_error("unknown option "+k.toStdString());}
    return o;
}
// ---------------------------------------------------------------- make
void make(const juce::File& folder,const Options& o){
    if(folder.getChildFile("chiave.txt").exists())throw std::runtime_error("this folder already holds a session");
    must(folder.createDirectory());const auto saved=folder.getChildFile("stato");must(saved.createDirectory());
    std::vector<int> genres;if(o.genre>=0||o.project!=juce::File())genres.push_back(std::max(0,o.genre));else for(int g=0;g<numGenres;++g)genres.push_back(g);
    std::map<juce::String,std::uint32_t> rivals;if(o.rival!=juce::File()){juce::StringArray l;l.addLines(o.rival.loadFileAsString());for(const auto& x:l){const auto f=juce::StringArray::fromTokens(x," ","");if(f.size()>=2)rivals[f[0].paddedLeft('0',2)]=(std::uint32_t)f[1].getLargeIntValue();}}
    juce::String sheet="giro;stile;ascolto;preferita;battuta;strumento;motivo;battute da riscrivere;minuti\n",guide,seen="giro;posto;seed;punteggio;novita';hook;prima battuta libera del lead;note del lead nel drop;difetti\n",key="NON APRIRE prima di aver finito la scheda.\ngiro;versione;percorso;seed;punteggio\n",state;juce::Random dice((juce::int64)o.seed*7919+17);int number=0;
    for(int genre:genres){
        Project open;if(o.project!=juce::File())must(loadProject(o.project,open));else open=openAsTheApp(genre,o.vocals,o.phrase);if(o.vocals)open.settings.vocalsPresent=true;if(o.phrase>=0)open.settings.vocalPhrase=o.phrase;const int style=normaliseGenre(open.settings.genre);
        std::vector<SongPrint> heard;rememberOpenSong(heard,open);
        for(int k=0;k<o.rounds;++k){
            const std::uint32_t seed=(o.seed*7717u+(std::uint32_t)number*0x9e3779b9u)|1u;const auto r=press(open,seed,heard);const auto name=juce::String(++number).paddedLeft('0',2);
            must(saveProject(r.before,saved.getChildFile("prima-"+name+".fga")));state<<name<<" "<<(juce::int64)seed<<" "<<(juce::int64)r.chosen<<" "<<(k==0?1:0);for(const auto& e:r.choice.entries)state<<" "<<(juce::int64)e.seed;state<<"\n";
            struct Version {const Project* song;juce::String road;std::uint32_t seed;double score;};std::vector<Version> versions;
            const auto offer=[&](const Project& song,const juce::String& road,std::uint32_t s){for(auto& v:versions)if(sameSong(*v.song,song)){v.road<<" = "<<road;return;}versions.push_back({&song,road,s,reviewSong(song).score});};
            auto older=r.before;const bool duel=rivals.count(name)>0;if(duel)generateNewTake(older,Scope::song,0,0,rivals[name]);   // against another version of the choice, only where the two keep different songs
            offer(r.winner,"scelta",r.chosen);if(!duel)offer(r.direct,"diretta",seed);if(!duel&&r.choice.entries.size()>1)offer(r.second,"seconda",r.choice.entries[1].seed);
            if(duel)offer(older,"precedente",rivals[name]);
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
                guide<<"    "<<letter<<"  groove: battute "<<bars(song,drop,drop+1);if(back>=0)guide<<"   break e ritorno: battute "<<bars(song,rest,back+1);guide<<"\n";
                key<<name<<";"<<letter<<";"<<versions[i].road<<";"<<(juce::int64)versions[i].seed<<";"<<juce::String(versions[i].score,3)<<"\n";}
            for(const char* phase:{"groove","ritorno","brano"})sheet<<name<<";"<<styles[style].name<<";"<<phase<<";;;;;;\n";}
            rememberSong(heard,r.choice.entries[0].print);open=r.winner;}}
    write(saved.getChildFile("candidati.csv"),seen);
    write(folder.getChildFile("scheda.csv"),sheet);write(folder.getChildFile("chiave.txt"),key);write(saved.getChildFile("giri.txt"),state);
    write(folder.getChildFile("leggimi.txt"),juce::String(juce::CharPointer_UTF8(
        "Ascolta sempre con gli stessi suoni e allo stesso volume. Apri A.fga, B.fga e C.fga nell'app: partono gia' in loop sul groove.\n"
        "1. Prima il groove, poi il break con il suo ritorno, alla fine il brano intero per lo sviluppo.\n"
        "2. In scheda.csv scrivi la lettera preferita, oppure pari. Poi la battuta, lo strumento e il motivo, e quanto c'e' da riscrivere (battute e minuti) per avere una base utilizzabile.\n"
        "3. Apri chiave.txt solo quando hai finito, oppure usa: fga_song_lab reveal CARTELLA\n"
        "Se le versioni sono poche, due strade hanno dato lo stesso brano.\n\n"))+guide);
    std::cout<<number<<" rounds in "<<folder.getFullPathName()<<"\n";
}
// ---------------------------------------------------------------- replay
int replay(const juce::File& folder){
    const auto saved=folder.getChildFile("stato");juce::StringArray lines;lines.addLines(saved.getChildFile("giri.txt").loadFileAsString());lines.removeEmptyStrings();if(lines.isEmpty())throw std::runtime_error("no session in this folder");
    std::map<juce::String,std::map<juce::String,juce::String>> roads;{juce::StringArray key;key.addLines(folder.getChildFile("chiave.txt").loadFileAsString());for(const auto& l:key){const auto f=juce::StringArray::fromTokens(l,";","");if(f.size()>=4&&f[0]!="giro")if(f[1].isNotEmpty())for(const auto& road:juce::StringArray::fromTokens(f[2],"=",""))roads[f[0]][road.trim()]=f[1];}}
    std::vector<SongPrint> heard;int wrong=0;
    for(const auto& line:lines){const auto f=juce::StringArray::fromTokens(line," ","");Project before;must(loadProject(saved.getChildFile("prima-"+f[0]+".fga"),before));if(f[3]=="1"){heard.clear();rememberOpenSong(heard,before);}
        const auto r=press(before,(std::uint32_t)f[1].getLargeIntValue(),heard);juce::StringArray why;bool ok=(std::uint32_t)f[2].getLargeIntValue()==r.chosen;for(size_t i=0;i<r.choice.entries.size()&&4+(int)i<f.size();++i)ok=ok&&(std::uint32_t)f[4+(int)i].getLargeIntValue()==r.choice.entries[i].seed;
        juce::Array<juce::File> places;folder.findChildFiles(places,juce::File::findDirectories,false,f[0]+"-*");
        for(const auto& [road,song]:std::map<juce::String,const Project*>{{"scelta",&r.winner},{"diretta",&r.direct},{"seconda",&r.second}}){Project kept;if(!roads[f[0]].count(road))continue;if(places.isEmpty()){ok=false;continue;}must(loadProject(places[0].getChildFile(roads[f[0]][road]+".fga"),kept));const auto level=difference(kept,*song);if(level.isNotEmpty()){ok=false;why.add(road+": "+level);}}
        if(!ok){++wrong;std::cout<<"round "<<f[0]<<" is not the same"<<(why.isEmpty()?juce::String(": scelta o ordine"):": "+why.joinIntoString("; "))<<"\n";}
        rememberSong(heard,r.choice.entries[0].print);}
    std::cout<<lines.size()-wrong<<" of "<<lines.size()<<" rounds written again note for note\n";return wrong?1:0;
}
// ---------------------------------------------------------------- reveal
// The sheet is read whole before the key speaks: every round needs its three answers, once each, with a letter that round has, or "pari".
int reveal(const juce::File& folder){
    std::map<juce::String,std::map<juce::String,juce::String>> key;juce::StringArray lines;lines.addLines(folder.getChildFile("chiave.txt").loadFileAsString());for(const auto& l:lines){const auto f=juce::StringArray::fromTokens(l,";","");if(f.size()>=4&&f[0]!="giro"&&f[1].isNotEmpty())key[f[0]][f[1]]=f[2];}
    lines.clear();lines.addLines(folder.getChildFile("scheda.csv").loadFileAsString());if(key.empty()||lines.isEmpty())throw std::runtime_error("no session in this folder");
    const juce::String comma=lines[0].containsChar(';')?";":lines[0].containsChar('\t')?"\t":",";juce::StringArray wrong,phases{"groove","ritorno","brano"};
    std::map<juce::String,std::map<juce::String,juce::String>> given;std::map<juce::String,std::map<juce::String,std::map<juce::String,int>>> votes;std::map<juce::String,std::array<double,3>> work;juce::String reasons;
    for(int i=1;i<lines.size();++i){auto f=juce::StringArray::fromTokens(lines[i],comma,"\"");for(auto& x:f)x=x.unquoted().trim();const auto row="riga "+juce::String(i+1);if(f.joinIntoString("").isEmpty())continue;if(f.size()<4){wrong.add(row+": mancano dei campi");continue;}
        const auto id=f[0].paddedLeft('0',2),phase=f[2].toLowerCase(),v=f[3].toUpperCase();if(!key.count(id)){wrong.add(row+": il giro "+f[0]+" non esiste");continue;}if(!phases.contains(phase)){wrong.add(row+": l'ascolto deve essere groove, ritorno o brano");continue;}
        if(given[id].count(phase)){wrong.add(row+": il giro "+id+" ha gia' una risposta per "+phase);continue;}given[id][phase]=v;
        if(v.isEmpty()){wrong.add(row+": manca la preferenza");continue;}if(v!="PARI"&&!key[id].count(v)){wrong.add(row+": "+f[3]+" non e' una versione del giro "+id);continue;}
        const auto road=v=="PARI"?juce::String("pari"):key[id][v];++votes[f[1]][phase][road];++votes["Tutti gli stili"][phase][road];
        if(f.size()>8&&v!="PARI"&&(f[7]+f[8]).isNotEmpty()){auto& w=work[road];w[0]+=f[7].getDoubleValue();w[1]+=f[8].replaceCharacter(',','.').getDoubleValue();w[2]+=1;}
        if(f.size()>6&&(f[4]+f[5]+f[6]).isNotEmpty())reasons<<"  "<<id<<" "<<f[1]<<", "<<phase<<", "<<road<<": battuta "<<f[4]<<", "<<f[5]<<". "<<f[6]<<"\n";}
    for(const auto& [id,roads]:key)for(const auto& phase:phases)if(!given[id].count(phase))wrong.add("giro "+id+": manca la riga "+phase);
    if(!wrong.isEmpty()){std::cout<<"La chiave resta chiusa, la scheda va completata:\n  "<<wrong.joinIntoString("\n  ")<<"\n";return 1;}
    for(const auto& [style,byPhase]:votes){std::cout<<style<<"\n";for(const auto& phase:phases)if(byPhase.count(phase)){std::cout<<"  "<<phase<<":";for(const auto& [road,n]:byPhase.at(phase))std::cout<<"  "<<road<<" "<<n;std::cout<<"\n";}}
    for(const auto& [road,w]:work)std::cout<<road<<": da riscrivere in media "<<juce::String(w[0]/w[2],1)<<" battute, "<<juce::String(w[1]/w[2],1)<<" minuti\n";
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
            folder.deleteRecursively();std::cout<<"Song lab checks passed\n";return 0;}
        std::cout<<"fga_song_lab make FOLDER [--genre N] [--project FILE] [--rounds N] [--seed N] [--vocals] [--phrase 0-4] [--rival FILE]\nfga_song_lab replay FOLDER\nfga_song_lab reveal FOLDER\nfga_song_lab calibrate [--songs N] [--base N] [--genre N] [--vocals] [--phrase 0-4]\n";return a.isEmpty()?0:2;
    }catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<"\n";return 1;}
}
