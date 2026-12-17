<p align="center"><img src="Resources/arranger.png" alt="Fase Groove Arranger" width="160"></p>

<h1 align="center">Fase Groove Arranger</h1>

<p align="center">
  <b>Il brano completo con i motori di Piano, Drums, Guitar e Lead, in un'unica app standalone.</b><br>
  di <b>Fabio 'Pitch' Serra</b> · Windows, macOS &amp; Linux · gratuito e open source
</p>

<p align="center"><a href="README.md">🇬🇧 English</a> · <b>🇮🇹 Italiano</b></p>

<p align="center">
  <a href="docs/GUIDA.md"><b>📖 Guida di utilizzo</b></a> ·
  <a href="CHANGELOG.it.md">🆕 Novità</a> ·
  <a href="#compilare-e-scaricare">⬇️ Download</a> ·
  <a href="#ecosistema-e-crediti">☕ Sostieni il progetto</a> ·
  <a href="PRIVACY.it.md">Privacy</a> · <a href="LICENSE">Licenza</a>
</p>

---

**[Scarica l’ultima release](https://github.com/wsx79/fasegroovearranger/releases/latest).** I pacchetti verificati per Windows, macOS universal e Linux sono nella sezione **Assets**. È un’applicazione iniziale di sviluppo.

Fase Groove Arranger **crea MIDI** per un brano completo in 15 generi, inclusi Techno ed Electro House. Scegli genere, tonalità, giro e groove; ascolta con i suoni guida, modifica le note e assegna i tuoi campioni o strumenti VST3/AU. I motori originali sono già inclusi: non occorre installare i singoli plugin.

Clic sui nomi delle sezioni per ascoltare dal punto scelto; la selezione dei clip conserva la riproduzione. Durata MIDI modificabile anche nei Drums e coda naturale dei campioni. Finestre strumento e VST in primo piano, centrate alla riapertura.

**CREA CON IA** scrive note MIDI modificabili e l’arrangiamento dalla tua richiesta, usando gli strumenti assegnati. Scegli OpenAI, Claude, Gemini, DeepSeek, Groq, OpenRouter Free oppure Ollama, controlla l’anteprima e APPLICA con Annulla disponibile. Ollama locale è la scelta iniziale: senza chiave API, con rilevamento dei modelli installati e verifica della connessione. Sul computer servono Ollama e un modello di testo scaricato. Le API online richiedono la tua chiave, conservata solo in memoria. I cataloghi cloud si aggiornano dal compositore; Groq, OpenRouter Free e alcuni modelli Gemini offrono API gratuite con limiti. [Configurazione IA e API gratuite](docs/GUIDA.md#servizi-ia-modelli-e-api-gratuite).

Pannelli strumento in finestre separate, ottava generale Lead e tracce MIDI scritte a mano (**+ MIDI**, fino a 32 tracce totali). Rinomina le tracce con doppio clic sul nome nell’inspector o mixer. Le rigenerazioni del piano scelgono figure più distinte nello stesso genere.

![Fase Groove Arranger](docs/images/guide_arrangement.png)

La vista DAW comprende inspector laterale, mixer a 18 canali con master, righello e locatori di loop, clip indipendenti con divisione al cursore, taglia/copia/incolla, duplicazione, eliminazione, spostamento e selezione multipla, adattamento dell’intero brano e scorrimento in riproduzione. La struttura in alto resta una guida modificabile: le sue modifiche conservano le posizioni MIDI.

Lo zoom segue il puntatore (rotella sul righello o Ctrl/Cmd+rotella); Maiusc+rotella scorre in orizzontale. Z inquadra la selezione e Ctrl/Cmd+L la mette in loop. Nell’editor MIDI trovi anche spostamento con le frecce, passi di ottava, taglia, duplica e incolla al cursore.

## Funzioni

- Lead monofonico con il motore originale, quattro timbri synth e mixer delle dodici corsie; i vecchi progetti ricevono Lead vuoto conservando le parti esistenti.
- Inspector compatto diviso in traccia, suono, mix e clip, con comandi e undo invariati.
- 18 tracce: Kick, Snare, Clap, Rim, Closed Hat, Open Hat, Ride, Shaker, Tambourine, Conga, Cowbell, Tom, Crash, Basso, Piano, Archi, Chitarra e Lead. La chitarra conserva le sue 12 parti in una sola traccia.
- Arrangiamenti secondo genere e groove: Intro, Main, Breakdown, Build-up, Drop e Outro. La durata deriva dalle frasi musicali; le sezioni restano modificabili.
- Generazione di brano, traccia, sezione o singolo clip; blocchi di generazione, annulla/ripeti e MIDI salvato nel progetto.
- Pannelli strumenti e piano roll grande separati: ogni batteria mostra solo lo strumento scelto, la chitarra tutte le sue parti. Il piano mantiene i controlli estesi, DNA, Morph, Voicing Coach, Varianti e circolo delle quinte.
- Disegno, spostamento, durata e dinamica delle note, selezione multipla, quantizzazione, trasposizione e copia/incolla. Importazione MIDI PPQ.
- Suoni guida originali, campioni personali, uno strumento VST3/AU e fino a otto effetti in serie per traccia, oltre a una catena insert separata sul master. Editor e stato salvati nel progetto. Il browser è quello dei groove FaseGroove: prima i motori interni, poi i produttori, con la ricerca. All’avvio scansiona i percorsi VST3 configurati; l’elenco è un KnownPluginList di JUCE. Percorsi in OPZIONI → IMPOSTAZIONI → PLUGIN.
- **STUDIO**: accesso dall’inspector per i campioni, zoom con rotella/pizzicamento, tagli automatici e tastiera sempre visibile con note in riproduzione, default annullabili, tooltip descrittivi, preset portatili, sincronizzazione di tempo e altezza, registrazione di note MIDI, take WAV da ingresso/mix con importazione e render della traccia, due gruppi e riverbero/delay comuni. Raccolta e ricollegamento dei campioni per progetti portatili. Vedi la [guida](docs/GUIDA.md).

<p><img src="docs/images/asio-compatible-logo-bw.png" alt="ASIO Compatible" width="110"></p>

- Windows: supporto driver ASIO® per schede audio a bassa latenza (Steinberg ASIO SDK 2.3.4, opzione GPLv3). ASIO è un marchio registrato di Steinberg Media Technologies GmbH.

- Mixer con uscita M/GA/GB, pulsanti A/riverbero e B/delay su ogni traccia e pannello Bus e mandate con quattro strip verticali, manopole per mandate/Pan/effetti, fader in dB e meter allineati, M/S.
- Studio in vista strumento: una sola waveform a tutta larghezza, cinque moduli compatti con valori e didascalie sotto le manopole, selettore di modalità e caricamento tramite trascinamento audio.
- Ascolto campioni in Studio: Play/Stop isolato e ripetizione opzionale, con modifiche udibili in tempo reale, nota MIDI e accordatore audio con nota rilevata, cent e Hz.
- Browser dei campioni (**B**): cartelle salvate e preferiti, percorso e cronologia, ricerca, filtro per tipo e ordinamento, informazioni sul file, ascolto e caricamento nel campionatore di una traccia con doppio clic o trascinandolo sulla traccia.
- Progetti `.fga`, salvataggio atomico e autosave locale; volume, pan, mute, solo, meter e loop di brano o sezione.
- Export MIDI multitraccia o separato, WAV stereo 24 bit e MP3 stereo 320 kbps, mix completo o singoli stem. L'encoder MP3 è incluso.
- Sei lingue e tooltip, pannello OPZIONI con IMPOSTAZIONI / INFO, dimensione interfaccia e verifica aggiornamenti GitHub disattivabile.
- Guide in italiano e inglese, privacy, licenze e crediti della famiglia.

## Primo brano

1. Scegli genere, tonalità, giro e groove, poi **NUOVO ARRANGIAMENTO**.
2. Clicca il nome per selezionare la traccia; l’ingranaggio ambra accanto a Solo apre i parametri dello strumento. Doppio clic sul clip per il piano roll.
3. Usa **NUOVA TRACCIA**, **NUOVA SEZIONE** o **NUOVO CLIP** per un'altra take. Blocca ciò che vuoi conservare.
4. Scegli un suono guida, un campione o **CARICA VST3 / AU**. **APRI VST** apre i suoi controlli.
5. Salva il progetto `.fga`, poi usa **ESPORTA** per MIDI, WAV o MP3.

I parametri di generazione valgono per la prossima generazione. Il MIDI già scritto resta modificabile; il tempo cambia subito la riproduzione.

## Compilare e scaricare

CMake 3.22+, compilatore C++17 e JUCE **8.0.18-security** (scaricato in fase di build, oppure `-DJUCE_DIR=/percorso/JUCE`).

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j2
ctest --test-dir build -C Release --output-on-failure
```

Scarica da [Releases](https://github.com/wsx79/fasegroovearranger/releases/latest): **FaseGrooveArranger-Windows-Setup.exe** usa lo stesso installer italiano/inglese della famiglia, con menu Start e disinstallazione. Ci sono gli ZIP portatili per Windows, macOS universale e Linux, uno ZIP per piattaforma. **OPZIONI → IMPOSTAZIONI → VERIFICA ORA** scarica l’aggiornamento; **INSTALLA ORA** esegue il setup o sostituisce la copia portatile scrivibile e riapre l’app. Progetti e preferenze restano. La 0.7.0 e le precedenti richiedono una prima installazione manuale. Dettagli nella [guida](docs/GUIDA.md#1-installazione). Il setup Windows non è firmato; macOS usa la firma ad hoc/Developer ID opzionale della famiglia. Build di sviluppo anche in Actions → Artifacts.

Per provare i soli motori: `bash scripts/test-core.sh` (g++ oppure il compilatore indicato da `CXX`) o CMake con `-DFGA_BUILD_APP=OFF`. Entrambi leggono lo stesso elenco [`cmake/core-sources.txt`](cmake/core-sources.txt); la CI esegue anche lo script autonomo e verifica il MIDI prodotto.

`-DFGA_BUILD_TESTS=OFF` esclude gli eseguibili di test separati. `-DFGA_SELF_TESTS=OFF` esclude indipendentemente i collaudi CLI/UI interni all’app. Entrambe le opzioni sono ON per default; la CI di distribuzione impacchetta attualmente lo stesso binario usato per le prove native.

Potenziometri e icone rinnovano inspector e home. Doppio clic sul nome della traccia apre l’inspector; accanto ad Armonia trovi zoom e Adatta brano. Con mixer chiuso compare il meter master. Clicca la posizione per alternare battute e tempo trascorso/residuo, conservando la griglia musicale.

## Guide e privacy

- [Guida italiana](docs/GUIDA.md) · [English guide](docs/GUIDE.md)
- [Privacy e permessi](PRIVACY.it.md) · [Privacy](PRIVACY.md)
- [Architettura e provenienza](docs/ARCHITECTURE.md) · [Confronto UI famiglia](docs/FAMILY_ALIGNMENT.md)
- [Licenze di terze parti](THIRD_PARTY_NOTICES.md) · [Verifiche](docs/VALIDATION.md)

Questa versione è una workstation MIDI in sviluppo. Editing audio distruttivo, warping delle tracce audio, insert esterni sui bus, sidechain audio esterno e registrazione delle automazioni dei controller MIDI non sono implementati (la compensazione della latenza dei plugin sì). Sono disponibili fino a otto insert per traccia, con rinomina, bypass, riordino e automazioni dei parametri. Il master ha una catena insert dedicata, applicata al mix completo ed esclusa dagli stem individuali. I plugin girano nel processo dell'app e richiedono l'architettura corretta; la compatibilità va provata con i plugin effettivi.

I suoni guida sono sintetizzati, non librerie commerciali campionate. Per la produzione finale puoi usare i tuoi strumenti. WAV è senza perdita; MP3 aggiunge il ritardo/padding del codec.

## Ecosistema e crediti

[Fase Groove Piano](https://github.com/wsx79/fasegroovepiano) · [Fase Groove Drums](https://github.com/wsx79/fasegroovedrums) · [Fase Groove Guitar](https://github.com/wsx79/fasegrooveguitar)

Creato da **Fabio 'Pitch' Serra / FS Pitch — DJ & Producer**. Assistenza allo sviluppo: **Claude (Anthropic)** e **Codex (OpenAI)**. JUCE, font Inter (SIL OFL) e componenti elencati negli avvisi inclusi. Software libero **AGPL-3.0-or-later**.

[Ko-fi](https://ko-fi.com/fabios1979) · [PayPal](https://paypal.me/fabios79) · [Spotify](https://open.spotify.com/artist/29iQGuXML8LEw3xRp1dNRP)

[Arrangiamenti da club: fonti, scelte musicali e verifica](docs/CLUB_ARRANGEMENT.md).

[Anteprima inspector](docs/images/inspector.png)
