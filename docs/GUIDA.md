# Guida di utilizzo – Fase Groove Arranger

*🇬🇧 [English version](GUIDE.md)*

<p align="center"><img src="logo.svg" alt="Fase Groove Arranger" width="560"></p>

Fase Groove Arranger **crea MIDI** di brani per soulful, deep, jackin’ house e gli altri generi
della famiglia: scegli tonalità, accordi e groove, ascolti il brano con i suoni guida e poi
**esporti MIDI o audio nella DAW**, oppure usi direttamente i tuoi campioni e strumenti VST3/AU.

**Indice**

1. [Installazione](#1-installazione)
2. [Primo giro in 60 secondi](#2-primo-giro-in-60-secondi)
3. [L’interfaccia, sezione per sezione](#3-linterfaccia-sezione-per-sezione)
4. [Esportare MIDI e audio nella DAW](#4-esportare-midi-e-audio-nella-daw)
5. [Usare gli strumenti in tempo reale](#5-usare-gli-strumenti-in-tempo-reale)
6. [Costruire un brano: intro, break, drop](#6-costruire-un-brano-intro-break-drop)
7. [Ricette soulful house](#7-ricette-soulful-house)
8. [Domande frequenti e problemi](#8-domande-frequenti-e-problemi)
9. [Ascolta la mia musica](#9-ascolta-la-mia-musica)

**Accesso rapido:**

- [Servizi IA e API gratuite](#servizi-ia-modelli-e-api-gratuite)
- [Campionatore e Studio](#studio-campionatore-registrazione-e-campioni)
- [Mixer e mandate](#mixer-gruppi-e-mandate)
- [Automazioni](#pan-master-e-parametri-vst)
- [Battute e tempo trascorso](#battute-e-tempo-trascorso)
- [Esportazione](#4-esportare-midi-e-audio-nella-daw)
- [Salvare e verificare i preset dei plugin](#salvare-e-verificare-i-preset-dei-plugin)

La guida è aggiornata alla **0.128.0**. Le schermate accompagnano le procedure; alcune usano i nomi inglesi. L’icona **?** nell’app apre questa stessa guida, con ricerca, indice e immagini ingrandibili.

La **0.57.0** scrive la melodia del Lead per genere: ritmi propri, frasi con motivo, risposta e cadenza, linee per grado, ribattute o a salti nell’equilibrio dello stile. La **0.56.0** fa suonare la band insieme (nel Latin il montuno del piano guida e chitarra e Lead rispondono nelle pause; nell’Afro chitarra e Lead si alternano per frase), dispone archi e chitarra attorno a Lead e basso, aggiunge SVILUPPA (risposte al tuo tema), profili di articolazione VST, la barra del percorso in ogni editor di plugin, i badge AUTO/TRIM, il mixer leggibile e le sorgenti cliccabili in Bus & Send. La **0.55.0** fa lavorare sul suono gli assistenti Mix e Mastering, non solo sui volumi: EQ per traccia, compressori inseriti dove mancano, mandate di riverbero e delay, sidechain della cassa e, sul master, EQ, compressore glue e limiter con lookahead che raggiunge il LUFS obiettivo sotto il tetto dBTP (ogni modifica selezionabile, confronto A/B e un solo Annulla). La **0.53.0** aggiunge il taglio delle clip dal bordo sinistro e legge il tempo salvato nei loop (ACID, Apple Loop, nome del file). La **0.52.0** ha permesso allo Studio di modificare stem e loop sulla timeline: tagli, velocità e guadagno si riflettono sulla clip. La **0.51.0** ha dato a pulsanti e potenziometri un aspetto hardware 3D e impedisce a potenziometri e fader di seguire la rotellina del mouse. La **0.50.0** ha portato il trascinamento fluido delle clip con SNAP on/off e griglie più fini, clip audio dai file trascinati con rilevamento di tempo e tonalità, l’Energia di sezione e una Durata obiettivo che costruisce il brano sulla lunghezza richiesta.

La **0.45.0** aggiunge un breve stop di tutta la band prima di alcuni drop, build-up che crescono verso il drop, un NEW FEEL che cambia solo tempi e dinamiche e assistenti Mix/Mastering più chiari, con le misure in card.

La **0.44.0** aggiunge il supporto ASIO® su Windows (scegli **ASIO** in **Dispositivo audio / buffer**), nuove finestre di EQ, compressore, riverbero, delay e Bus & Send, e pattern Vocal Chops per la jacking house. ASIO è un marchio registrato di Steinberg Media Technologies GmbH.

La **0.43.2** aggiorna il piano roll: entrando è attiva **Selezione**, mentre scala evidenziata, griglia e altre opzioni restano memorizzate. Usa **NOTE TRACCIA** per nascondere temporaneamente le note attive e leggere quelle della traccia di riferimento, anche se si sovrappongono. La riproduzione continua; riattiva il pulsante per modificare le note. La scala segue le armonie delle sezioni e le celle degli accordi seguono la griglia della timeline. Vedi la [revisione del piano roll](PIANO_ROLL_REVIEW.md).

La **0.43.1** corregge l’armonia delle clip rigenerate che attraversano progressioni di sezione diverse. Le clip vengono separate al cambio armonico conservando periodo e fase del loop; blocchi e altre clip restano protetti. Gli accordi del righello seguono la fase suonata, il Lead evita micro-note involontarie, le lane elettroniche rispettano i controlli e la rigenerazione della chitarra varia anche la frase principale. I loop corti conservano una sorgente udibile. Una take Strings richiesta con lo stile globale Off non sparisce più premendo Applica: Off rimane il valore predefinito per un nuovo brano. Le note salvate rimangono intatte finché non modifichi o rigeneri. Vedi il [nuovo controllo armonico](HARMONY_RECHECK.md).

Nella **0.43.0**, tutti i 15 generi usano frasi armoniche e arrangiamenti più vari e coerenti. Le nuove canzoni cambiano anche la sequenza delle sezioni; intro e outro automatici offrono 16/32 battute con finestre ritmiche pulite di otto battute per il mix DJ. Risposte del Lead e ingressi delle percussioni sviluppano il brano, con lift differenti per generi organici ed elettronici. Forme personalizzate, armonie locali e blocchi sono rispettati. L’EQ parametrico aggiunge potenziometri Frequenza/Guadagno/Q, valori editabili, icone dei filtri basate sulla risposta reale, impostazioni dell’analizzatore salvate e Undo/Redo coerente. Vedi le revisioni di [arrangiamento](ARRANGEMENT_REVIEW.md), [armonia](HARMONY_REVIEW.md) ed [EQ](EQ_REVIEW.md).

Cambiare durata, ordine o presenza di una sezione sposta MIDI, automazione e loop insieme a quella sezione. Con l'armonia di sezione attiva, i controlli degli accordi, i vocal chop e la tonalità del MIDI seguono quella sezione.

Le funzioni della 0.32.0 e i relativi comandi sono descritti in Migliorie 0.32.0 nel repository: regioni audio e fade, armonia per sezione, groove, EQ/sidechain/freeze, LUFS, espressione MIDI e AI per sezione.

---

## 1. Installazione

Questa guida descrive Fase Groove Arranger. Scarica il pacchetto del tuo sistema dall’[ultima release](https://github.com/wsx79/fasegroovearranger/releases/latest).

### Installer Windows (consigliato)

Apri **FaseGrooveArranger-Windows-Setup.exe**, scegli italiano o inglese e segui lo stesso wizard delle altre app Fase Groove. Installa l’app standalone, le guide, privacy/licenze e i collegamenti nel menu Start; il collegamento sul desktop è facoltativo. Arranger contiene già i quattro motori Piano, Drums, Guitar e Lead: non servono i plugin Fase Groove o un’altra DAW. Solo il setup richiede i permessi di amministratore. Disinstalla dalle impostazioni di Windows: progetti, esportazioni e preferenze locali restano.

### Installazione manuale (tutti i sistemi)

| Sistema | Pacchetto famiglia | Avvio |
|---|---|---|
| Windows 10/11 x64 | `FaseGrooveArranger-Windows.zip` | Estrai e avvia `Standalone/Fase Groove Arranger.exe`. |
| macOS 11+, Intel + Apple Silicon | `FaseGrooveArranger-macOS.zip` | Estrai, copia l’app da Standalone in Applicazioni e aprila. |
| Linux | `FaseGrooveArranger-Linux.zip` | Estrai e avvia `Standalone/Fase Groove Arranger`. Conserva i permessi di esecuzione. |

Le build seguono la famiglia: uno ZIP per piattaforma e il setup Windows, senza archivi con versione duplicati. Sono incluse guide, licenze e informazioni sui sorgenti; le prove di validazione restano in un artifact Actions separato. Da Actions estrai prima lo ZIP dell’artifact e poi il pacchetto contenuto. Il setup Windows non è firmato. macOS usa la procedura della famiglia: firma ad hoc iniziale, Developer ID/notarizzazione se configurati. Possono comparire gli avvisi di sicurezza del sistema, come nelle altre app.

### Aggiornamenti, come nella famiglia Fase Groove

**OPZIONI → IMPOSTAZIONI → VERIFICA ORA** cerca e scarica il pacchetto corretto. La verifica con download automatico è attiva inizialmente; puoi disattivarla qui per lavorare offline. La schermata della famiglia mostra versione scaricata e novità, con **INSTALLA ORA / PIÙ TARDI / IGNORA QUESTA VERSIONE**.

Salva il progetto prima di **INSTALLA ORA**. Le copie Windows installate eseguono di nuovo il setup in modo silenzioso e si riaprono, mantenendo cartella e preferenze. Le copie portatili scrivibili sostituiscono questa app sul posto e si riaprono; se la sostituzione fallisce vengono ripristinati i file precedenti. In una cartella protetta viene mostrato il download da installare manualmente. Prima dell’installazione viene verificato lo SHA-256 dell’allegato GitHub. Non viene installato nulla senza premere INSTALLA ORA; per i progetti non salvati resta la normale conferma di chiusura.

Download e preparazione rimangono in `Downloads/Fase Groove Arranger updates`, oppure in Documents se Downloads non esiste. Progetti, campioni, esportazioni e autosave non vengono sostituiti. **0.7.0 e precedenti:** installa questa release una volta manualmente; il vecchio pulsante DOWNLOAD apre la pagina release. Dalle versioni successive funziona l’aggiornamento integrato. Su Linux verifica e download usano `curl` di sistema.

**Al primo avvio:** clicca l’**icona altoparlante** in alto a destra, poi **Dispositivo audio / buffer**. Scegli uscita e buffer per ascoltare. L’ingresso audio si abilita da queste impostazioni oppure quando scegli di registrarlo in Studio; non viene aperto automaticamente all’avvio. Su macOS autorizza il microfono se vuoi registrare un ingresso.

**Windows, ASIO®:** in **Dispositivo audio / buffer** scegli **ASIO** come tipo di dispositivo per usare il driver ASIO della tua scheda audio a bassa latenza. Windows Audio (WASAPI) e DirectSound restano disponibili. ASIO è un marchio registrato di Steinberg Media Technologies GmbH.

<p align="center"><img src="images/asio-compatible-logo-bw.png" alt="ASIO Compatible" width="120"></p>

> Parti dal suono guida. Puoi ascoltare e costruire tutto il brano prima di scegliere i tuoi strumenti.

---

**Progetti in Esplora file (Windows).** Nell’installer lascia selezionato **Associa i progetti .fga a Fase Groove Arranger**. I progetti mostrano l’icona di Arranger e il doppio clic apre il file, anche con l’app già avviata. Un’associazione già scelta per un’altra app viene rispettata: usa **Apri con → Scegli un’altra app → Fase Groove Arranger** e imposta l’app predefinita per `.fga`. La versione ZIP non registra associazioni automaticamente. Disinstallare Arranger conserva i progetti.

## 2. Primo giro in 60 secondi

1. Nel menu del genere scegli **Soulful**.
2. Scegli il groove: la durata segue il genere e lo sviluppo delle frasi, senza un numero di minuti imposto.
3. Premi **NUOVO ARRANGIAMENTO**: compaiono intro, parti principali, break e outro.
4. Premi **AVVIA** o la **barra spaziatrice** e ascolta.
5. Fai doppio clic su un **clip del piano** nella parte principale: si apre il piano roll grande. Sposta una nota o cambia la sua dinamica.
6. Torna con **< ARRANGIAMENTO**. Seleziona **Piano** e, nell’inspector, scegli **BUILT-IN**, **CAMPIONE** o **VST / AU**. Con il suono guida, l’ingranaggio della riga apre il pannello musicale originale; con un VST apre il suo editor; con un campione apre il sampler in **Studio**. Il tooltip indica la destinazione.
7. Premi **SALVA**, dai un nome al progetto e poi **EXPORT** per salvare un WAV, un MP3 o il MIDI.

Vuoi un'altra versione? **RIGENERA TRACCIA** cambia solo lo strumento scelto; **RIGENERA CLIP** cambia solo quella traccia in quella sezione. **ANNULLA** ti riporta al tentativo precedente. **GENERA BRANO** scrive sei versioni e tiene la migliore, preferendo quella più lontana dagli ultimi brani generati. Lavora su una copia per circa mezzo secondo su un computer recente: intanto il brano aperto non cambia, **Esc** ferma e la barra di stato mostra il tempo sul tuo. Se modifichi il brano mentre GENERA scrive, resta il tuo. Per sentire le versioni lasciate da parte apri il menu accanto e scegli **UN’ALTRA VERSIONE DI QUESTO BRANO**: vale finché non modifichi il brano.

**Che cosa GENERA decide per scelta:**

- **La cassa resta ferma.** È una scelta e vale in ogni stile, anche dove il resto della batteria è suonato. La sua dinamica non cambia mai da sola; riposa solo in pochi punti della forma (intro, break, fine del build-up, a volte una battuta dell’ultimo drop).
- **Ogni brano è di qualcuno.** Prima che la band suoni, il programma decide di chi è il brano e dà un ruolo a ogni strumento in ogni sezione. In un brano il piano porta tutto; in un altro tiene un accordo e tace, arpeggia, risponde solo nelle pause, suona una linea di note singole o aspetta il drop. Lo stesso vale per chitarra, basso, archi e lead. I ruoli possibili cambiano da stile a stile.
- **Se un ruolo non ti piace, cambialo.** **RIGENERA CLIP** su una strofa, un drop o un break dà a quello strumento un altro modo di suonare in quella sezione (il lead cambia melodia, non ruolo); **RIGENERA TRACCIA** lo cambia in tutto il brano. **APPLICA** lo lascia com’è.
- **I silenzi fanno parte del brano.** Se una traccia è vuota in una sezione, di solito è una scelta: entra dopo, e si sente. Se la vuoi anche in quella strofa o in quel drop, **RIGENERA CLIP** la fa suonare. Basso e batteria non restano soli a lungo: dopo otto battute circa qualcuno entra con una parte semplice. Techno fa eccezione, ed Electro aspetta di più.
- **Ogni parte nuova si accorda con le altre.** Quando rigeneri uno strumento, la sua parte evita le note a un semitono da quelle che gli altri stanno suonando. Le altre tracce non cambiano.
- **Lead sul tuo plugin: pitch bend a 2 semitoni.** Portamenti e vibrato sono scritti per quell’estensione. Se il suono del tuo plugin usa 12 o 24 semitoni, il lead sembra stonato: cambia quel valore nel plugin.
- **Il drop colpisce più della strofa,** almeno il 3 % di attacchi in più per battuta, in ogni stile e in ogni brano nuovo. Se serve, la strofa lascia andare qualche ornamento e si ferma prima di svuotarsi: ogni stile ha il suo minimo. Le battute della strofa hanno anche un massimo, che solo gli accenti e il tema possono superare.
- **Quello che senti è quello che esporti.** FEEL è già nelle note: ascolto, MIDI e stem usano le stesse.
- **Al massimo due parti melodiche colpiscono lo stesso levare**, tre in Afro e Latin. Il limite non scende sotto due: con una parte sola il groove si svuoterebbe. A fine frase una parte in più può condividere l’accento. La regola viene riletta alla fine, sulle parti finite, in tutte le sezioni.
- **L’armonia automatica cresce.** Dalla seconda strofa l’ultimo accordo può cambiare per preparare il ritorno al primo. Deep, Chill, Afro, Latin e gli stili elettronici tengono i loro accordi, e gli accordi che scrivi tu in una sezione restano come li hai scritti.
- **Il break canta l’hook.** Il lead lo dice a metà velocità, con note tenute, e sale nell’ultima nota verso la ripartenza. Mentre canta, piano, pad e chitarra scendono sotto di lui. Quando tace per due battute, negli stili guidati dal piano risponde piano il riff del drop. Con **VOCE PRESENTE** il break resta alla voce; Techno ed Electro tengono il loro.
- **La strofa ha una melodia che torna.** La prima frase del lead è il tema delle strofe: le frasi dopo, e la seconda strofa, la riprendono e cambiano il finale. In una strofa lunga la terza frase porta un’altra idea.
- **Il build-up cresce fino al drop.** Le tastiere salgono di registro senza ricadere, in un modo che cambia da un brano all’altro; il basso cresce ma resta sotto il drop, che entra pieno. Cambiano anche gli accordi della salita, il modo in cui il basso tiene la nota e la rullata di snare, clap, tom e cassa. Sale una mano per volta: se la rullata parte presto, cassa e charleston aspettano. Anche gli stili che tengono la loro batteria hanno quattro modi di salire. Due build-up dello stesso brano non sono mai uguali. Nei build-up lunghi le tastiere possono prendere fiato una volta, a metà.
- **Il build-up annuncia l’hook** dell’ultimo drop, piano, dove il lead riposa. Techno, Electro House e Dance Stabs lo annunciano con il loro pulse.
- **Un drop può essere spoglio.** Lo fanno arrivare anche la cassa che torna, un silenzio prima, il registro, il basso e l’accordo, non solo più note.
- **Nell’ultimo drop succede qualcosa una volta sola.** Che cosa e in quale battuta cambia da un brano all’altro. In Techno ed Electro House si toglie: la cassa per una battuta, i piatti o il basso per due, oppure resta il riff da solo.
- **Le batterie cambiano da un brano all’altro.** In Afro House ogni brano sceglie dove battono clap e snare, chi li suona, quando si apre il piatto e la figura delle conga; **RIGENERA TRACCIA** su una di queste ne dà un’altra. Negli stili house cambiano clap e piatto aperto, attorno al due e al quattro. In Techno ed Electro House cambia lo snare che chiude le frasi. In Jackin’ il piatto aperto suona uno o due levare nell’intro, tre nella strofa e tutti nel drop.
- **Ogni brano entra ed esce a modo suo.** Nell’intro e nell’outro cambia quale strumento della batteria arriva per primo e quale resta per ultimo. La cassa e le frasi di otto battute restano regolari, per il mix. Afro House e Latin House tengono le loro.
- **L’ultimo drop suona con tutta la band.** La chitarra entra con gli altri e prosegue dove nel primo drop si fermava. Negli stili da club alcuni brani lo aprono spoglio per quattro battute, apposta.
- **Nell’ultimo drop di Deep House e Chill un accordo può cambiare** ogni secondo giro.
- **La quinta battuta del primo drop non è sempre del lead.** Senza voce, in alcuni brani la riprende il piano o la chitarra e il lead risponde subito dopo. Quando resta al lead e gli accordi sono gli stessi, ripete la prima battuta nota per nota: l’hook si sente due volte prima di cambiare. In Techno ed Electro il riff torna ogni due battute.
- **Dove il piano risponde al lead la chitarra si sposta sotto** e suona più leggera; nel resto del drop non cambia.
- **In Soulful e Chill l’ultimo drop sale** di circa una terza e poi torna: il punto cambia da un brano all’altro. Nel Neo Soul il lead suona un filo dietro al tempo.
- **Ogni brano ha i suoi musicisti:** piano, chitarra e basso hanno un modo proprio di stare sul tempo. HUMANIZE ne regola la libertà; a zero suonano sul tempo scritto. Techno ed Electro restano precise.
- **Ogni stile ha le sue melodie** e la chitarra pennata giù sul tempo, su in levare. Se imposti tu la direzione della pennata, resta quella che hai scelto.
- **L’accompagnamento ascolta la melodia:** sotto la melodia, o sotto il cantante, piano, pad e chitarra suonano più piano; nelle pause tornano avanti. Techno ed Electro tengono il loro livello.
- **Ogni parte si può suonare davvero** (stili suonati): il charleston è aperto o chiuso, mai tutti e due insieme, e questo vale anche in Techno ed Electro; gli accordi del piano stanno in due mani; il pad passa da un accordo all’altro per la via più vicina; il basso salta al massimo un’ottava. Le note interne del piano e quelle del pad evitano di stare a un semitono dalla melodia; la nona accanto alla terza minore del piano resta, perché è il colore dell’accordo.
- **Il basso chiude la frase con la band:** dove le tastiere si appoggiano su un colpo nuovo a fine frase, il basso lo suona con loro oppure risponde subito dopo. La scelta cambia da uno stile all’altro e da una frase all’altra, e lo stesso gesto non torna per molte frasi di fila, nemmeno con una pausa in mezzo. In Techno ed Electro la seconda strofa e l’ultimo drop si sviluppano una frase alla volta.
- **L’ultimo drop sviluppa la melodia e la fa respirare:** la chiamata resta quella del primo drop; poi la melodia va avanti, si chiude con due note, si ferma, entra una battuta dopo, dice una battuta e aspetta oppure ne dice due, ascolta e chiude. Dove lascia spazio, tastiere o chitarra riprendono l’hook e l’altra mano si fa da parte; se la risposta non può suonare, per esempio perché la sua clip è vuota e bloccata, l’accompagnamento resta. In Afro e Latin le conga suonano il ritmo di quella risposta. La Techno tiene il riff; con **VOCE PRESENTE** la melodia lascia spazio al cantante.
- **Ogni canzone ha il suo momento** (stili suonati): una volta sola, nell’ultimo drop, la band batte insieme il ritmo dell’hook, il basso canta l’hook con la melodia, il basso tace per due battute e poi rientra, la band si ferma sul primo colpo di due battute e lascia sola la melodia, oppure il piano o la chitarra cantano con lei una terza o una sesta sotto. Quale e dove dipende dal brano e da quello che fa la melodia. Dopo, in molti brani, una mano riprende un pezzo dell’hook e lo porta nella frase seguente. Serve un brano con almeno due drop, l’ultimo di 16 battute o più. Con **VOCE PRESENTE** resta, sotto il cantante: basso e batteria sono gli stessi con e senza la voce.
- **Il giro di basso torna:** strofe e drop riprendono la linea della prima volta e poi la sviluppano. Electro House ne scrive una nuova per l’ultimo drop. In Techno, per otto battute dell’ultimo drop, il basso cambia nota sotto un riff che resta uguale.
- **Ogni drop ha il suo ingresso:** in quasi ogni brano ce n’è uno pieno, con cassa, basso e accordo sul primo colpo; negli altri il basso o l’accordo possono entrare subito dopo. In un brano con più drop, due di seguito non arrivano mai dalla stessa fermata.

> Hai trovato una parte che ti piace? Apri il suo pannello e accendi **BLOCCA TRACCIA** o **BLOCCA CLIP** prima di provare altre varianti.

---

Le nuove rigenerazioni del piano confrontano gli attacchi della figura precedente con quelli estratti dal generatore del genere: una diversa velocity o umanizzazione da sola non conta come un nuovo ritmo. APPLY e il caricamento di un progetto mantengono la figura salvata; i segmenti bloccati restano protetti.

## 3. L’interfaccia, sezione per sezione

<p align="center"><img src="screenshot.png" alt="Interfaccia" width="900"></p>

### Interfaccia attuale

I pulsanti sono tasti in rilievo che si abbassano quando li premi. Le scelte attive (sorgenti sonore, **BLOCCA TRACCIA**, **SNAP**) restano abbassate con un riquadro ambra e una leggera luce interna; dopo un clic non resta nessun bordo ambra. Le azioni principali come **GENERA BRANO**, **SEARCH** e **STUDIO** hanno un sottile filo **ambra** in alto; piano, basso, archi, chitarra e batteria mantengono i colori della famiglia.
Ogni pulsante ha il suo tooltip. Clicca il nome per selezionare la traccia; l’ingranaggio accanto a Solo apre i controlli dello strumento. Doppio clic sul clip per le note.

In alto trovi i comandi del progetto, il trasporto e quello che vale per tutti: **tempo, tonalità e scala**. Sotto scegli genere e giro di accordi; la durata mostrata è quella risultante. La parte grande è il brano, con le sezioni in orizzontale e gli strumenti in verticale.

Cambiare **tonalità o scala** nel display superiore aggiorna subito gli accordi e rigenera le parti armoniche sbloccate. Anche **Densità**, **Swing** e **Feel** aggiornano il MIDI generato; **Annulla** ripristina le note precedenti. **SEARCH** o **Ctrl/Cmd+K** apre la ricerca rapida: la **X** chiude la finestra. **MODIFICA ACCORDI** apre il circolo delle quinte interattivo; **Maiusc+clic** apre il menu accordi.

| Dove | Cosa trovi |
|---|---|
| **NUOVO · APRI · SALVA · SALVA COME** | Un progetto nuovo, l'apertura e il salvataggio dei tuoi brani. |
| **AVVIA · FERMA · LOOP** | Ascolto, ritorno all'inizio e ripetizione della zona scelta. Il cursore azzurro mostra dove sei. |
| **Genere e durata** | Il genere determina la forma; la durata è un risultato di groove e frasi armoniche, mostrato senza un cursore dei minuti. |
| **PROGRESSIONE · MODIFICA ACCORDI** | I giri pronti e la modifica dei singoli accordi. La riga HARMONY mostra il giro attuale. |
| **Arrangiamento** | Le clip MIDI mostrano le note, anche quando pilotano un campione. Le regioni audio registrate mostrano la forma d’onda del frammento; l’anteprima dell’intero campione è in Studio. |
| **Nome della traccia** | Seleziona la traccia; l’ingranaggio apre il plugin caricato, il campione in Studio oppure i controlli originali del suono guida. |
| **Doppio clic sul clip / E** | Apre l'editor MIDI grande, soltanto per quella traccia e quella sezione. |
| **Altoparlante · ingranaggio · ?** | Audio e autosave; opzioni, lingua e crediti; guida. Le icone sono in alto a destra. |

I colori seguono gli strumenti: **ambra** per piano e cassa, **azzurro** per basso e rullanti/clap, **verde** per i piatti, **viola** per le percussioni, **rosso** per archi e tom/crash. Nella chitarra ogni gruppo di pennate ha il suo colore.

Trascina il **bordo inferiore del nome di una traccia** per cambiarne l’altezza in modo indipendente (40–240 pixel). Le altre tracce conservano la propria altezza; le durate MIDI restano invariate. Il doppio clic sul bordo ripristina l’altezza iniziale; **Esc** annulla il trascinamento. Le altezze vengono ricordate tra le sessioni.

**M** e **S** accanto al nome di una traccia fanno mute e solo senza aprirla. Il clic sui nomi delle sezioni avvia la riproduzione dal punto indicato. Lo **ZOOM** cambia quanto brano vedi.

Nell’arrangiamento, **doppio clic sul nome di una traccia** (per esempio Kick) seleziona la traccia e apre l’inspector. Il cursore e la riproduzione non si spostano. La **X** compatta nell’angolo dell’inspector lo chiude; **I** o l’icona nella barra superiore lo riaprono. Per rinominare usa invece il nome dentro l’inspector o nel mixer, oppure il menu destro.

Il **volume master**, la **densità delle note**, **Swing** e **Feel** nella schermata principale sono potenziometri: trascina in verticale/orizzontale o modifica il valore numerico. Nell’inspector anche **Volume** e **Pan** hanno potenziometri, con valori sotto; il doppio clic riporta il volume a 0 dB o il pan al centro. Le unità e l’effetto musicale dei controlli restano quelli descritti nelle sezioni seguenti.

I tre potenziometri principali **Densità**, **Swing** e **Feel** applicano i valori che scegli alle parti generate sbloccate, compresi i Vocal chops. Densità modifica l’attività delle parti automatiche, Swing ritarda gli offbeat e Feel varia tempi e dinamica; i pattern scritti a mano e gli accenti fondamentali del genere possono mantenere il numero di note. Durante il trascinamento senti e vedi gli aggiornamenti; al rilascio viene sempre applicato l’ultimo valore. Le sorgenti dei loop, le loro ripetizioni e il carattere Techno/Electro House restano coerenti.

Ogni **RIGENERA** che estrae una nuova variante di brano, sezione, traccia o clip sceglie anche nuovi valori di Densità, Swing e Feel adatti al genere, e aggiorna la posizione dei tre potenziometri. Le tue regolazioni manuali non congelano le rigenerazioni successive: puoi modificarle di nuovo dopo ogni variante. APPLICA e i cambi di accordi conservano il feel effettivo di ogni take. Le parti escluse da una rigenerazione parziale lo mantengono anche quando riapplichi le loro impostazioni senza modificarle. Muovere un potenziometro globale applica esplicitamente quel parametro a tutte le parti generate sbloccate. **NUOVO ARRANGIAMENTO** riutilizza il MIDI esistente; i blocchi continuano a proteggere le parti. Annulla/Ripristina comprendono note e parametri.

### Spazio di lavoro DAW

**+ TRACCIA → VOCAL CHOPS** aggiunge una seconda linea solista, separata dal Lead, con poche note sincopate e pause di quattro battute. È pensata soprattutto per una voce tagliata nella Jackin’ House. Prima del campione usa un suono guida; carica la voce con **LOAD SAMPLE** e apri **STUDIO**: vengono preparate automaticamente le slice, che puoi rifinire con **AUTO SLICE**, marker, intonazione e inviluppo. Ogni nota MIDI seleziona una slice.

Nel pannello Vocal chops, **DENSITY** decide quante note scrivere, **GATE** la loro durata MIDI e **HUMANIZE** le piccole variazioni temporali. **RND LANE** e i consueti comandi Rigenera scrivono un’altra frase; le pause maggiori in intro, break e outro lasciano spazio al mix. In modalità Slices la porzione audio suona fino al suo termine: rifiniscila in Studio, mentre Gate resta la durata MIDI. I blocchi di traccia/clip proteggono le note. Un cambio di numero o tasto iniziale delle slice rimappa le note sbloccate conservando ritmo, durate e velocity, anche nella sorgente dei loop. Il preset e Annulla mantengono questa associazione.

La traccia si può rinominare ed eliminare come una traccia aggiunta manualmente. Le tracce MIDI normali restano escluse dalla generazione automatica; le tracce Vocal chops partecipano alla rigenerazione del brano. Il Lead e gli ID degli strumenti esistenti restano quelli del progetto.

**ELIMINA TRACCIA MIDI** nell’inspector, o **tasto destro → Elimina traccia MIDI**, rimuove soltanto una traccia aggiunta con + TRACCIA. **ANNULLA** la ripristina con note, nome, suono ed effetto; le tracce successive mantengono i propri dati. Le tracce fisse degli strumenti generativi non si eliminano; la parte opzionale Vocal chops si può rimuovere.

**+ SEZIONE** apre un piccolo menu: scegli Main, Intro, Breakdown, Build-up, Drop oppure Outro. La sezione scelta viene inserita dopo quella selezionata; ANNULLA ripristina la forma precedente.

Dopo una rigenerazione lo zoom si adatta automaticamente: il brano intero nell’arrangiamento, la durata del clip e l’intervallo delle note nell’editor MIDI.


**+ TRACCIA**, nell’angolo sopra le intestazioni delle tracce (o col tasto destro su una traccia), permette di aggiungere una **traccia MIDI** vuota, una **traccia audio** (scegli un file: parte dalla battuta 1, ad esempio la voce per ARRANGIA DALLA VOCE), **VOCAL CHOPS**, **SUB BASS** (una sinusoide mono che suona le stesse note del basso nell’ottava più bassa, tenuta, asciutta o regolare secondo il brano; dove il basso vive già laggiù, come in Techno ed Electro House, quasi tutte le note sono alla sua stessa altezza e il sub tiene il pavimento sotto la linea invece di raddoppiarne ogni attacco; con ducking sulla cassa e controlli di pump/sidechain nel Pannello Strumento) o **COUNTER MELODY** (una seconda voce con una sua idea, che si muove mentre il Lead tiene o tace, con densità, chorus e rigenerazione nel Pannello Strumento; **RIGENERA TRACCIA** ne scrive un’altra). Entrambe seguono un nuovo basso, Lead o accompagnamento solo nelle battute cambiate, e non toccano le clip che hai ritoccato a mano finché non le rigeneri. Su una traccia MIDI manuale scrivi le note a mano, assegna un suono guida, un campione o un VST/AU dall’inspector e usa clip, loop, effetti, automazioni ed export come sulle altre tracce. Sono disponibili fino a **32 tracce totali**. GENERA BRANO, i cambi di genere e gli accordi conservano le tracce scritte a mano e aggiornano automaticamente `Vocal chops`, `Sub bass` e `Counter melody`. Doppio clic sul **nome nell’inspector o nel mixer** per rinominare qualsiasi traccia; resta disponibile anche il menu destro → Rinomina. Il pulsante con la tastiera apre direttamente lo strumento VST assegnato; ogni effetto si apre dalla propria riga in **EFFETTI**.

L’**INSPECTOR** laterale segue la traccia e il clip selezionati: volume in dB, pan, mute/solo, blocchi di generazione, campione o VST e accesso ai pannelli originali. Il piccolo **pulsante di chiusura** nell’angolo superiore destro lo nasconde e restituisce tutta la larghezza all’arrangiamento. Per riaprirlo usa l’**icona inspector nella barra superiore** oppure **I**. L’icona nella barra superiore resta sempre disponibile. Trascina il **bordo destro** del pannello per regolarne la larghezza; il doppio clic sul bordo ripristina quella predefinita. La dimensione scelta viene ricordata. Se lo spazio verticale è ridotto, scorri il pannello.

Sulla riga **ARMONIA**, a destra sopra **BUS E MANDATE**, trovi **zoom − / cursore / zoom +** e **ADATTA BRANO**. Quest’ultimo inquadra tutta la durata del brano nella larghezza disponibile, anche quando il browser è aperto. Zoom e adattamento non modificano MIDI, snap o Annulla. Le altezze delle tracce restano come le hai impostate.

Il **MIXER** mostra le tracce nell’ordine musicale e un master fisso a destra. I nomi (Kick, Snare, ecc.) sono in alto; la scelta suono guida/sample/VST è in basso. Ogni fader cambia soltanto l’audio; le velocity MIDI restano invariate. I meter si spengono in pausa. L’indicatore **CLIP** del master segnala il superamento del livello massimo: cliccalo per azzerarlo. **ABBASSA MIXER**, in alto a destra nel mixer, richiude i fader e recupera spazio per le tracce; resta una barra con **RIAPRI MIXER**, che ripristina l’altezza precedente. Funzionano anche **MIXER / F3**. Trascina l’intestazione del mixer per regolarne l’altezza; il doppio clic ripristina quella predefinita. La dimensione scelta viene ricordata; i canali scorrono orizzontalmente quando lo spazio non basta.

Quando il mixer è chiuso, la scritta MIXER/livelli viene sostituita da un **meter stereo del master**, con livello in dB e memoria dei picchi. Segue il segnale audio effettivo; riaprendo il mixer scompare e tornano le strip con il proprio master.

Le **linee verticali colorate all’inizio delle sezioni** riprendono il colore della relativa intestazione. Indicano soltanto il punto d’ingresso di Intro, Main, Answer e delle altre parti, senza riempire tutta la sezione.

- **Clic nel clip o nella griglia**: seleziona senza spostare il cursore o interrompere l’ascolto. **Clic in alto sui nomi delle sezioni**: posiziona il cursore e avvia subito la riproduzione da quel punto. Il righello numerato resta disponibile per posizionare il cursore e gestire il loop. **Doppio clic** o **E** apre l’editor MIDI.
- **Bordo destro del clip**: trascina per accorciare o estendere soltanto quel loop, a passi di un beat; **Maiusc** permette passi di un quarto di beat. Il MIDI si ripete senza cambiare velocità o dinamiche. Accorciare non cancella la sorgente: riallungando la recuperi. Puoi superare il confine della sezione; il clip esteso ha precedenza sulle parti coperte della stessa traccia, senza raddoppiare le note.
- **Bordo sinistro del clip** (qualsiasi traccia; prendilo nella metà bassa della clip, la metà alta la sposta): trascina per spostare l’inizio della clip lasciando fermo il finale. Su una traccia generata il primo taglio dall’inizio la svincola dalle sezioni, come quando sposti una clip. Una clip audio parte più avanti o più indietro nel suo file, così puoi tagliare un inizio silenzioso o non voluto (non si va prima dell’inizio del file); una clip MIDI lascia le note rimaste dove erano nel tempo.
- **Bordo destro dell’intestazione di sezione**: ridimensiona la guida a passi di una battuta. Si spostano Intro, Main, Break e le etichette successive; clip, locatori e automazione volume restano nelle loro posizioni musicali. Il tasto destro permette di rinominare, cambiare funzione, inserire, duplicare, riordinare o eliminare una sezione della guida. **Esc** annulla; **UNDO** ripristina.
- **Trascina un clip** per spostarlo lungo la timeline o su un’altra traccia; **Alt-trascina** lo copia. Lo spostamento lascia uno spazio vuoto nella posizione originale. Le sovrapposizioni a destinazione vengono sostituite conservando i frammenti esterni. La traccia di destinazione mantiene il proprio suono; il MIDI della batteria viene adattato alla sua corsia. **Maiusc-clic** seleziona altri clip sulla stessa traccia; **Ctrl/Cmd+A** li seleziona tutti.
- **Taglia, copia, incolla, dividi, duplica ed elimina** sono nel menu del tasto destro sul clip e sulla tastiera. Incolla usa il cursore: clicca sul righello numerato, anche dopo la fine attuale, per scegliere la posizione. Dividi taglia il clip selezionato al cursore; Duplica mette le copie dopo l’intervallo selezionato. Elimina lascia uno spazio vuoto. Scorciatoie: **Ctrl/Cmd+X / C / V**, **S o Ctrl/Cmd+E**, **Ctrl/Cmd+D**, **Canc / Backspace**.
- **SNAP** attivo (acceso): spostamento delle clip, trascinamento dei bordi e locatori del loop seguono la griglia scelta accanto (Battuta, 1/2, 1/4 … 1/32, o Auto secondo lo zoom). **SNAP** spento: sposti e tagli liberamente a mano. Tieni **Maiusc durante il trascinamento** per fare il contrario solo per quel gesto. Tasto destro nello spazio vuoto per **Crea clip MIDI vuoto**. Doppio clic sul clip per modificare le note nell’editor completo dello strumento originale.
- **Clic sul righello delle battute**: sposta il cursore nel punto esatto, come sul righello dell’editor MIDI; **Maiusc-trascina**: imposta l’intervallo di loop. Le due estremità restano visibili anche quando LOOP è spento.
- La barra sopra la timeline contiene **GRIGLIA**, **ZOOM SELEZIONE**, **LOOP SELEZIONE**, **ADATTA BRANO / F** (tutta la forma), **SEGUI** (scorrimento durante la riproduzione) e **AUTOMAZIONE**; a destra **GUITAR LEADS**, poi **INSPECTOR / I**, **BROWSER / B** e **MIXER / F3** mostrano o nascondono i pannelli.
- Trascina un file MIDI o un campione sulla riga della traccia desiderata: viene assegnato proprio a quella traccia.

La selezione multipla nel piano roll mantiene le distanze fra le note anche ai bordi della sezione o dell’intervallo MIDI. Le modifiche alla guida conservano loop e automazione. Posizioni dei clip, sorgenti dei loop e spazi vuoti vengono salvati nel formato .fga 2; i progetti precedenti restano leggibili. Per riaprire una timeline modificata usa la versione 0.6.0 o successiva.

### Comporre con l’IA

<p align="center"><img src="images/guide_ai_it.png" alt="Compositore IA: esempio con Groq e quota gratuita" width="900"></p>

Il pulsante **CREA CON IA**, con le scintille nella barra dell’arrangiamento, apre il compositore in una finestra separata. L’IA scrive le note MIDI e le sezioni; ascolti con **suoni guida, campioni e VST/AU già assegnati** alle tracce. Tutte le note restano modificabili.

1. Scegli **SERVIZIO**. **Ollama · locale, senza API** è la scelta iniziale e non richiede chiavi: sul computer devono essere aperti Ollama e un modello di testo già scaricato. Per usare il cloud scegli Groq, OpenRouter Free, Gemini, DeepSeek, OpenAI o Anthropic / Claude; segui [Servizi IA, modelli e API gratuite](#servizi-ia-modelli-e-api-gratuite) per creare la chiave e controllare quote e costi.
2. Scegli **MODELLO**. Per Ollama lascia normalmente `http://127.0.0.1:11434` e premi **VERIFICA**: compaiono solo i modelli locali installati; senza connessione o modelli **COMPONI** resta disabilitato. Per il cloud incolla la chiave API, scegli un suggerimento o premi **AGGIORNA** per il catalogo attuale; puoi anche scrivere un ID compatibile esatto. **Chiavi API / aiuto** apre la pagina ufficiale e mostra le istruzioni nell’anteprima; **GUIDA IA** apre il manuale. Le chiavi restano solo in memoria per la sessione.
3. Scegli **Nuovo brano** per sostituire l’intero MIDI conservando strumenti e mix, oppure **Modifica tracce selezionate** per riscrivere soltanto quelle abilitate, mantenendo forma, tempo e altre tracce. Spunta gli strumenti da usare. Le tracce bloccate non sono selezionabili e i clip bloccati restano intatti nella modifica mirata; per un nuovo brano devi sbloccare tracce e clip.
4. Descrivi il risultato: «Una canzone techno di 6 minuti a 138 BPM, intro da DJ, due drop, basso ipnotico e un lead che evolve». **Dal prompt** prende la durata dalla richiesta; in alternativa scegli i minuti dal menu. Il tempo IA può andare da 30 a 300 BPM, anche oltre i preset dei tredici generi. La durata viene adattata alla battuta più vicina.
5. Premi **COMPONI**. L’elaborazione avviene in background; **Annulla** la interrompe senza cambiare il progetto. L’anteprima mostra descrizione, durata, sezioni e numero di note per strumento. Risultati incompleti o non validi non vengono applicati.
6. Premi **APPLICA**. **Ascolta dopo Applica** avvia il brano; **ANNULLA / Ctrl+Z** ripristina la versione precedente. Il nuovo brano azzera le vecchie automazioni, così non conserva dissolvenze appartenenti alla forma precedente. La modifica mirata conserva quelle esistenti. Se hai modificato il progetto durante l’attesa, rigenera l’anteprima per includere le nuove modifiche.

Prima dell’anteprima le note del modello vengono controllate: ogni parte torna nel suo registro, il sub sta sotto il basso e l’accompagnamento cede dove terrebbe un semitono contro il Lead o il basso. La melodia non viene toccata e i clip bloccati vengono solo ascoltati. Il riepilogo dice quante note sono state spostate o tolte.

**PRECEDENTI** elenca le ultime 24 richieste che hai applicato, con data, servizio e modello; sceglierne una la riporta nel campo del testo. Sono salvate nel progetto: chi riceve il file `.fga` può leggerle. Le chiavi API non vengono mai salvate.

Per chiedere «cambia soltanto il basso», scegli **Modifica tracce selezionate**, abilita solo Bass e descrivi la modifica. Il contesto comprende armonia e un estratto del MIDI corrente; si inviano anche i nomi delle tracce e delle sezioni, mentre percorsi dei file, audio e stati dei plugin restano locali. Nessuna chiave API viene scritta nei progetti, nelle preferenze o nei file temporanei.

La qualità dipende dal modello. Per errori di autorizzazione verifica chiave e accesso al modello; per limiti o credito esaurito controlla il servizio. Un modello locale piccolo può produrre MIDI non valido: riprova con una richiesta più semplice o un modello più capace. I comandi tradizionali **APPLICA/RIGENERA** continuano a usare i motori originali e possono riscrivere le note IA: blocca le parti da conservare.

### Servizi IA, modelli e API gratuite

**GUIDA IA** nel compositore apre questo manuale. Le istruzioni seguenti riguardano le API per scrivere MIDI, non le app di chat o la generazione di file audio. Un abbonamento alla chat non include necessariamente credito API. I modelli non sono inclusi in Arranger. Servizi, quote e disponibilità possono cambiare; consulta sempre la console e i prezzi ufficiali del modello scelto.

| Servizio nel menu | Cosa serve | Gratuità e modelli iniziali |
|---|---|---|
| **Ollama · locale, senza API** | Ollama aperto e un modello di testo scaricato | Nessuna chiave o tariffa API per i modelli locali; usa le risorse del computer |
| **Groq · quota gratuita** | Account GroqCloud e chiave API | Piano Free con limiti; `openai/gpt-oss-20b`, `openai/gpt-oss-120b`, `qwen/qwen3.8-27b` |
| **OpenRouter Free** | Account OpenRouter e chiave API | `openrouter/free` e varianti disponibili `:free`; quote e disponibilità limitate |
| **Gemini · quota gratuita** | Account Google, progetto AI Studio e chiave API | Alcuni modelli hanno quote gratuite, per esempio `gemini-3.8-flash` e `gemini-3.5-flash-lite`; `gemini-4-argon` è a pagamento |
| **DeepSeek** | Account sulla piattaforma API, chiave e saldo/credito | API a consumo: `deepseek-flash`, `deepseek-v4-pro`; la chat gratuita non rende gratuita l’API |
| **OpenAI** | Account sviluppatore, chiave e fatturazione API | API a consumo; suggerimenti GPT-6.1 Sol/Terra, GPT-6 Luna/Astra, GPT-5.5 e GPT-5.4 Mini |
| **Anthropic / Claude** | Account sviluppatore, chiave e credito API | API a consumo; Claude Sonnet/Haiku/Opus 5.5 e Fable 5.1 |

#### Configurare un servizio online

1. Scegli **SERVIZIO**, poi **Chiavi API / aiuto**: si apre la pagina ufficiale delle chiavi e l’anteprima mostra le istruzioni per quel servizio. Registrati o accedi sul sito del fornitore. Crea una chiave API e copiala; non usare la password dell’account.
2. Incolla la chiave in **CHIAVE API · SOLO SESSIONE**. Arranger la maschera e la conserva soltanto in memoria. Ogni servizio mantiene la propria chiave durante la sessione; la chiusura dell’app richiede di reinserirla. Non incollarla nella descrizione del brano.
3. Scegli **MODELLO**, oppure premi **AGGIORNA** per leggere il catalogo attuale dal servizio. L’operazione non genera un brano e non invia il contesto musicale. Per il cloud puoi scrivere anche l’ID esatto di un modello di testo compatibile. L’elenco non certifica accesso, prezzo o qualità del risultato; immagini, voce, embedding e modelli non pertinenti vengono filtrati quando riconoscibili.
4. Se il catalogo non risponde, i suggerimenti e l’ID già scritto restano disponibili. Controlla chiave, rete e permessi. Non aggiungere `/v1` o indirizzi web alla chiave: gli indirizzi cloud sono già configurati. **SERVER OLLAMA** riguarda soltanto Ollama.
5. Scegli durata e strumenti, descrivi il brano e premi **COMPONI**. Controlla l’anteprima prima di **APPLICA**. **Annulla** interrompe l’attesa senza modificare il progetto; una richiesta già ricevuta può comunque essere conteggiata dal servizio.

#### Provare gratuitamente con Groq

Apri [GroqCloud / API Keys](https://console.groq.com/keys), crea l’account e una chiave. In Arranger scegli **Groq · quota gratuita**, incolla la chiave e seleziona `openai/gpt-oss-20b`. Lascia il piano **Free** nella console per usare la quota gratuita. Consulta [limiti ufficiali](https://console.groq.com/docs/rate-limits) e [modelli](https://console.groq.com/docs/models): i limiti riguardano sia richieste sia token e possono cambiare per account e modello. Arranger limita l’output richiesto a 4096 token, ma un arrangiamento con molte tracce può ancora superare la quota. Per la prima prova abilita solo Kick, Bass e Lead e chiedi «Un brano techno di 6 minuti con intro, due drop e outro, usando pattern brevi con variazioni». Se necessario genera una traccia alla volta con **Modifica tracce selezionate**.

#### Provare gratuitamente con OpenRouter

Apri [OpenRouter / Keys](https://openrouter.ai/settings/keys), crea l’account e una chiave, poi scegli **OpenRouter Free** e `openrouter/free`. Il router sceglie tra modelli gratuiti disponibili; può cambiare modello tra due richieste. **AGGIORNA** recupera le varianti di testo `:free` con prezzi di input/output dichiarati pari a zero: scegli una variante precisa per mantenerla nelle richieste successive. Non basta aggiungere `:free` a un modello a caso: deve esistere nel catalogo. Arranger rifiuta ID a pagamento e non imposta ripieghi a pagamento. Consulta [varianti gratuite](https://openrouter.ai/docs/guides/routing/model-variants/free) e [quote](https://openrouter.ai/docs/api/reference/limits). Disponibilità, limiti giornalieri e regole sui dati dipendono anche dal fornitore effettivo: la richiesta passa da OpenRouter a quel servizio. Non occorre acquistare credito per provare la quota gratuita disponibile; un saldo negativo o restrizioni dell’account possono comunque bloccarla.

#### Configurare Gemini

Apri [Google AI Studio / API Keys](https://aistudio.google.com/apikey), accedi, crea o seleziona un progetto e genera la chiave. In Arranger scegli **Gemini · quota gratuita** e un modello con livello gratuito disponibile per il tuo account, come `gemini-3.8-flash`. Verifica [prezzi per modello](https://ai.google.dev/gemini-api/docs/pricing), [paesi supportati](https://ai.google.dev/gemini-api/docs/available-regions) e quote del progetto in AI Studio. Non attivare fatturazione pensando che tutti i modelli restino gratuiti: il catalogo include anche modelli a pagamento. L’uso gratuito può essere soggetto a condizioni diverse sul trattamento dei dati; leggi i [termini Gemini API](https://ai.google.dev/gemini-api/terms) prima di inviare materiale riservato.

#### Configurare DeepSeek, OpenAI e Claude

Per **DeepSeek** crea la chiave in [DeepSeek Platform](https://platform.deepseek.com/api_keys), controlla [modelli e prezzi](https://api-docs.deepseek.com/quick_start/pricing/), scegli `deepseek-flash` o `deepseek-v4-pro` e verifica il saldo API. Per **OpenAI** usa [API Keys](https://platform.openai.com/api-keys) e controlla [modelli](https://developers.openai.com/api/docs/models) e [prezzi API](https://openai.com/api/pricing/). Per **Anthropic / Claude** usa [Claude Platform / Keys](https://platform.claude.com/settings/keys) e consulta [modelli e prezzi](https://platform.claude.com/docs/en/about-claude/models/overview). Poi incolla la chiave del servizio selezionato e scegli il modello, come nella procedura comune. Eventuali crediti promozionali non equivalgono a un piano gratuito permanente. Arranger non acquista credito e non cambia fornitore automaticamente.

#### Senza chiave: Ollama locale

Installa e apri [Ollama](https://ollama.com/download). Scarica un modello di testo, per esempio eseguendo `ollama pull qwen2.5:7b` nel terminale; richiede circa 4,7 GB su disco e RAM sufficiente. Scegli **Ollama · locale, senza API**, lascia `http://127.0.0.1:11434`, premi **VERIFICA** e seleziona il modello installato. Puoi indicare anche `127.0.0.1:11434` o un indirizzo terminante in `/api`: Arranger li normalizza. Se non risponde, avvia Ollama o `ollama serve` e ricontrolla l’indirizzo. La prima generazione può impiegare alcuni minuti. I modelli cloud di Ollama sono esclusi dall’elenco locale. Usando un server su un altro computer, il contesto viene inviato a quell’indirizzo: per restare sul dispositivo usa il server locale. Non serve una chiave di Groq, OpenAI o altri servizi.

#### Problemi, privacy e diritti di terzi

**401/403**: chiave errata, scaduta o modello non autorizzato; controlla il servizio selezionato. **402**: credito o limite di spesa API; verifica la console. **429**: quota di richieste/token raggiunta; attendi il ripristino o riduci gli strumenti. Nessun acquisto o ripiego a pagamento parte automaticamente. Se l’output è troncato o non è MIDI valido, l’anteprima non viene applicata: riduci la complessità o cambia modello. Un modello elencato può non supportare il formato richiesto o non essere accessibile al tuo account.

Il cloud riceve richiesta, nomi/ruoli delle tracce e contesto musicale limitato, non audio, campioni, percorsi o stati dei plugin. Le richieste di catalogo inviano solo i dati di connessione/autenticazione. Le politiche di conservazione e addestramento dipendono dal servizio e dal piano; con OpenRouter anche dal fornitore del modello. Per mantenere il contesto sul computer usa Ollama locale.

**Attribuzioni:** OpenAI e GPT appartengono a OpenAI; Anthropic e Claude ad Anthropic; Google, Gemini e AI Studio a Google; DeepSeek, Groq/GroqCloud, OpenRouter e Ollama ai rispettivi titolari. I modelli serviti possono appartenere ad altri autori: per esempio GPT-OSS a OpenAI e Qwen al progetto Qwen/Alibaba. Copyright, marchi e licenze rimangono dei rispettivi titolari; l’integrazione è indipendente, senza affiliazione o approvazione implicita. Arranger non distribuisce i loro modelli o servizi e non li concede sotto la propria licenza AGPL. Consulta **OPZIONI → Licenze e attribuzioni**, **Privacy e permessi** e le condizioni ufficiali dei fornitori per i dettagli. L’articolo [AIREITER sulle API gratuite](https://aireiter.com/it/blog/best-free-ai-api) è una lettura introduttiva; per configurazione, prezzi e quote fanno riferimento le fonti ufficiali collegate sopra. Le istruzioni qui sono originali.

### Browser dei campioni

**BROWSER / B** apre il browser dei campioni a destra dell'arrangiamento; mixer e timeline gli fanno spazio. Ricorda le tue cartelle, i preferiti e l'ultima cartella visitata, anche dopo il riavvio.

- **AGGIUNGI CARTELLA** aggiunge una cartella di campioni all'elenco in alto. Clic su una cartella per aprirla, sulla **stella** per renderla preferita (i preferiti restano in cima). Tasto destro per **Cambia cartella…**, **Rimuovi dall'elenco** o mostrarla nel file manager. Una cartella non raggiungibile (disco scollegato) è segnata **non disponibile**.
- Il **percorso** mostra dove sei dentro la cartella salvata: clicca una parte per risalire. **◀ ▶** scorrono le cartelle visitate, **↑** (o Backspace) sale di un livello.
- **Cerca** filtra per nome (devono comparire tutte le parole). I menu scelgono il tipo (tutto l'audio, WAV, AIFF, FLAC, OGG o tutti i file) e l'ordine (nome, data, dimensione, durata); la freccia lo inverte. Le cartelle vengono sempre per prime.
- Seleziona un file per vederne durata, formato, frequenza, canali e dimensione. **▶** lo ascolta (fino a 30 secondi, anche a brano fermo); **AUTO** ascolta ogni file che selezioni.
- **Doppio clic**, **Invio** o **CARICA · TRACCIA** carica il campione nel campionatore della traccia selezionata. **Trascina** un file sulla riga di una traccia per caricarlo lì: la riga si illumina durante il trascinamento. Annulla ripristina il suono precedente.
- Il campionatore legge WAV, AIFF, FLAC e OGG. Gli altri file audio (MP3, M4A…) compaiono con **n/d** e un messaggio chiaro invece di essere caricati.

Le cartelle vengono lette e le informazioni audio misurate in background: l'interfaccia resta reattiva anche con migliaia di file e il browser non consuma nulla quando è fermo.

### Studio: campionatore, registrazione e campioni

**STUDIO**, con l’icona della forma d’onda accanto a **CREA CON IA / AI COMPOSER**, apre una finestra sempre in primo piano. Chiudila con la X; alla riapertura torna al centro. Se il suono della traccia è **Campione**, nell’inspector compare **APRI CAMPIONATORE**. Nel menu del campionatore compaiono soltanto le tracce con campione, anche se il file è da ricollegare. Registrazione MIDI e media mantengono l’accesso a tutte le tracce; durante una take il cambio scheda non cambia la destinazione della registrazione.

#### Preparare e modificare un campione

<p align="center"><img src="images/guide_sampler.png" alt="Studio sampler" width="980"></p>

Trascina un file audio dal browser o dal sistema operativo sulla waveform, oppure premi **CARICA CAMPIONE**. I marcatori numerati individuano gli slice.

**CAMPIONATORE.** Carica WAV, AIFF, FLAC o OGG fino a 30 minuti e 512 MiB decodificati per file. Trascina il bordo più vicino sulla forma d’onda per tagliare inizio o fine; **rotella** e **pizzicamento sul trackpad** ingrandiscono attorno al puntatore; gesto orizzontale o **Maiusc+rotella** spostano la vista. Il **doppio clic** inquadra l’intero campione. **PASSAGGIO PER LO ZERO** aggancia il taglio a un punto vicino allo zero. Inizio/fine sono frazioni del campione: 0 = inizio, 1 = fine. Le dissolvenze e i tempi dell’inviluppo sono in secondi.

**Stem e loop sulla timeline.** Trascina un file audio sulla timeline: si apre lo Studio sulla nuova traccia audio. Quello che cambi lì aggiorna subito la clip: sposta **START** dove inizia il suono (o premi **TAGLIA SILENZI**) e la clip parte sul suono, nello stesso punto della timeline; sposta **END** e finisce lì. **SOURCE BPM** viene impostato quando carichi il campione: dal tempo salvato nel file (WAV acidizzato, AIFF Apple Loop), altrimenti dal nome ("124bpm"), altrimenti misurandolo; la barra di stato dice da dove arriva. **TEMPO SYNC** con **SOURCE BPM** la adatta al tempo del progetto senza cambiare l’intonazione; senza Tempo Sync, **TRASPOSIZIONE** e **FINE** cambiano velocità e intonazione insieme, e la clip si accorcia o si allunga di conseguenza. **GUADAGNO (dB)** regola il livello dell’audio, prima del fader della traccia. Per riaprirlo fai doppio clic sulla clip, oppure usa il pulsante strumento della traccia o **Modifica nello Studio** nel menu della clip (clic destro). Ogni modifica si annulla con un solo Annulla.

**INVILUPPO AMPIEZZA** sulla forma d’onda mostra e nasconde curva, maniglie e sviluppo del volume; inizialmente è nascosto. La scelta cambia soltanto la vista. **INVERTI** aggiorna anche l’onda: rispecchia la regione attiva oppure ciascuna fetta in modalità Tagli, seguendo l’audio.

- **Classico / durata nota** segue il Note Off MIDI; **One-shot** suona fino alla fine del campione anche se la nota è corta. Per crash e piatti usa One-shot.
- **LOOP** ripete la regione fra inizio e fine loop in modo classico. La dissolvenza del loop attenua la giunzione. **INVERTI** cambia la direzione di lettura.
- Nota radice, trasposizione e intonazione regolano l’altezza; **VOCI = 1** rende lo strumento monofonico. Attacco, decadimento, sostegno e rilascio formano l’inviluppo. Il filtro passa-basso ha taglio e risonanza; **VELOCITY** regola la risposta alla forza delle note.
- **SINCRONIZZA TEMPO** separa durata e altezza. Imposta i BPM originali del campione in **BPM DEL CAMPIONE**: il campione segue poi il tempo del progetto. Senza sincronizzazione la trasposizione cambia anche la velocità di lettura.
- **TAGLIO AUTOMATICO** rende immediatamente suonabili le fette. Scegli **Transienti** oppure **4 / 8 / 16 / 32 / 64 parti uguali**; il taglio rispetta la regione inizio/fine e assegna note consecutive dalla **PRIMA NOTA DEI TAGLI**. Selezionare la modalità **Tagli** senza marcatori li rileva automaticamente. Maiusc-clic aggiunge un taglio; clic destro elimina il più vicino. I pad e la tastiera restano visibili insieme; i tasti fuori mappatura sono attenuati. Il selettore del banco gestisce gruppi di 16 pad. **SCRIVI MIDI DEI TAGLI** sostituisce le note del clip con i trigger nella loro posizione ritmica originale; Annulla ripristina il clip. La scelta del metodo o del numero applica subito i tagli; il pulsante ripete l’analisi. Trascina le barre numerate per regolare la durata delle fette, senza superare i marcatori vicini. Ogni trascinamento è una sola operazione Annulla.
- **RIPRISTINA DEFAULT** azzera tagli, loop, inviluppo, filtro, intonazione e fette, torna alla radice e alle 8 voci iniziali e inquadra il campione. Conserva file, note MIDI e mix; è una sola operazione annullabile. Anche sulle tracce Drums i campioni conservano i pitch MIDI suonati, in tutte le modalità.
- La tastiera rimane nella parte inferiore anche quando scorri i controlli. Usa il mouse o **A W S E D F T G Y H U J K** dopo averle dato il focus; per una tastiera esterna scegli l’ingresso e attiva **INGRESSO MIDI**. Le note suonate dal MIDI del brano, dalla tastiera o dai pad si illuminano e il nome appare a destra. L’indicazione segue anche le code one-shot dopo il rilascio del tasto.
- I controlli sono divisi in cinque moduli: regione/loop, inviluppo ampiezza, intonazione e ascolto, filtro e slice/sync. Le manopole conservano i parametri originali e i valori numerici sotto sono modificabili. I tooltip descrivono l’effetto dei comandi e le unità: tieni il puntatore fermo sul controllo. Seguono l’opzione globale dei suggerimenti e funzionano anche nella finestra separata di Studio.
- **SALVA PRESET** crea un `.fgs` con una cartella dei campioni accanto. Sposta entrambi insieme. **APRI PRESET** ripristina campione, radice e parametri. I parametri sono salvati anche nel progetto e seguono Annulla/Ripristina.

**Scorrimento sicuro.** In Studio rotella e trackpad fanno navigare la vista: non cambiano livelli, parametri o menu passando sopra i controlli. Per modificare un valore trascina il controllo oppure digita nella casella numerica. Sopra la forma d’onda restano attivi zoom e spostamento.

#### Ascoltare e accordare il campione

**Ascolto del campione.** Premi **ASCOLTA CAMPIONE** per sentire soltanto la sorgente selezionata con i parametri del campionatore, prima di volume, mute, effetti e bus della traccia. Il brano si ferma conservando la posizione. **RIPETI ASCOLTO** ripete la regione per lavorare in continuo su filtro, intonazione, inviluppo e punti di taglio; non cambia il parametro LOOP del campionatore. **STOP** interrompe subito. Senza ripetizione la regione termina naturalmente; se il loop interno del campionatore è attivo, usa STOP per fermarlo. In modalità Slice viene ascoltata la prima slice: per le altre usa pad o tastiera. La nota ascoltata è evidenziata sotto. Cambiare campione o scheda, chiudere Studio, avviare il brano o registrare ferma l’ascolto. I tre comandi non modificano progetto, MIDI o cronologia Annulla.

**Accordatore del campione.** Durante l’ascolto isolato, la tastiera MIDI o la riproduzione del brano, **INTONAZIONE** misura l’audio del campionatore selezionato prima degli effetti della traccia: mostra nota, scarto in cent e frequenza in Hz. **+** indica un suono crescente, **-** un suono calante rispetto alla nota più vicina; il riferimento è La = 440 Hz. Regola **TRASPOSIZIONE** per i semitoni e **FINE (cent)** per la correzione fine: la lettura si aggiorna con il suono elaborato. La numerazione delle ottave segue la tastiera di Studio. L’indicazione NOTA MIDI resta il tasto MIDI di comando, che può essere diverso dalla nota reale del campione. L’accordatore funziona su suoni monofonici stabili, indicativamente da 35 a 1600 Hz, con una breve finestra di analisi; rumori, crash, accordi e transienti possono mostrare **Nota non stabile**. L’ultima nota stabile resta visibile per un secondo dopo la fine, indicata come **ULTIMA NOTA**, così puoi leggere anche campioni brevi; poi compare un trattino.

**Se il kick diventa molto basso dopo una modifica.** Usa prima **ANNULLA**. Se la sorgente è un campione, seleziona Kick e premi **RIPRISTINA DEFAULT** nel campionatore: conserva file, MIDI e mix. Se resta basso, controlla anche volume, mute/solo, automazioni, routing e livello/mute del gruppo assegnato, perché il reset del campionatore conserva il mix. Per individuare la causa esatta serve lo stato del progetto; la sola attenuazione non identifica un difetto del motore audio.

#### Registrare MIDI

<p align="center"><img src="images/guide_recording.png" alt="Studio recording" width="980"></p>

**REGISTRA MIDI.** Scegli un ingresso disponibile o usa la tastiera sullo schermo. AGGIORNA rileva anche i dispositivi collegati dopo l’apertura. **MONITOR** permette di ascoltare l’ingresso anche a trasporto fermo. Scegli nessun conteggio, una o due battute, quantizzazione disattivata o da quarti a trentaduesimi, e sovraincisione oppure sostituzione. La correzione in millisecondi compensa il ritardo dell’esecuzione. Premi **REGISTRA**, poi **TERMINA REGISTRAZIONE** per conservare la riproduzione o **STOP** per fermarla. Chiudere Studio termina la registrazione. Durante la registrazione i comandi di modifica sono protetti; **STOP** nella finestra principale e **Spazio** restano disponibili per terminare la take. Puoi riaprire Studio dal suo pulsante; la take viene applicata come un solo passo di Annulla. La quantizzazione sposta gli attacchi, conservando le durate; il pedale sustain viene trasformato in durate delle note. Sono registrati note e velocity, non curve di pitch bend o automazioni dei controller. Le tracce e i clip bloccati sono protetti.

#### Registrare audio e usare la take

1. Apri **STUDIO → REGISTRAZIONE** e seleziona la traccia di destinazione nel menu superiore. Il riquadro **REGISTRAZIONE AUDIO** è separato da quello MIDI.
2. Da **Ingresso audio / Mix master** scegli cosa catturare: il dispositivo d’ingresso oppure l’uscita udibile del brano. Prima configura un dispositivo audio dall’icona altoparlante → **Dispositivo audio / buffer**; per l’ingresso abilita i canali desiderati.
3. Posiziona il cursore sul righello, premi **REGISTRA AUDIO** e scegli il WAV da scrivere. Parte anche il trasporto. Il file è stereo a 24 bit, alla frequenza del dispositivo.
4. Premi **TERMINA REGISTRAZIONE** per completare il WAV; chiudere Studio completa comunque la take. La fine della take non riporta il brano all’inizio.
5. Premi **USA TAKE AUDIO**: viene aggiunta una nuova traccia campione con un clip nella posizione registrata. Se occorre, si prolunga la guida delle sezioni. **ANNULLA** rimuove la traccia conservando il WAV sul disco.

La take **Mix master** viene importata **muta** per evitare di raddoppiare il brano: attivala quando vuoi ascoltarla, tenendo conto del mix originale. Il WAV include già il trattamento del master; la traccia importata passa poi attraverso il mix corrente. La registrazione resta continua attraversando i loop: disattiva LOOP per riascoltare linearmente una take lunga.

Il taglio di una take audio conserva l’offset originale di ogni frammento e ne arresta la voce al bordo. Spostamento, copia e sovrascrittura mantengono il contenuto audio corretto; le take lunghe conservano tutta la durata sulla timeline. Il taglio di un loop MIDI conserva periodo e fase della sorgente: le successive estensioni continuano sulla griglia originale.

I progetti con feel dei take, regioni audio o fase dei loop usano lo schema file 5 e richiedono questa versione o una successiva per essere riaperti. Gli schemi precedenti restano leggibili.

L’allineamento comprende la latenza dei plugin e, per l’ingresso, quella del dispositivo. Il pre-roll prima dello zero viene escluso con un trim del sampler, senza tagliare il WAV. Le take troppo brevi rispetto al pre-roll o oltre i limiti del sampler restano sul disco; lo Studio spiega perché **USA TAKE AUDIO** non è disponibile. Un cambio di dispositivo/frequenza o un errore di scrittura interrompe la take con un avviso. Registrazione MIDI e audio non possono funzionare contemporaneamente.

**RENDER TRACCIA** salva in WAV il suono della traccia selezionata, con effetti, code e compensazione della latenza: è un bounce, non una nuova registrazione dall’ingresso.

**Latenza e livello.** Studio mostra compensazione e capacità: **262143 campioni**, circa 5,46 s a 48 kHz. Se il plugin supera il limite compare un avviso. La correzione in millisecondi della registrazione MIDI serve a rifinire il timing della propria esecuzione. Un overflow dell’ingresso viene segnalato: controlla la take senza perdere l’ascolto delle altre tracce. Il master live conserva i picchi float; se compare **CLIP**, riduci i livelli prima di esportare in PCM o MP3.

Il backup automatico attende che il trasporto sia fermo e l’audio quieto. Il salvataggio esplicito dello stato di un VST può produrre una breve pausa, secondo il plugin. Durante tale pausa l’ingresso audio continua a essere acquisito; una registrazione del master conserva l’uscita effettivamente udibile, incluso il silenzio.

#### Gestire campioni e progetti portatili

**CAMPIONI.** **RACCOGLI E SALVA** e **icona altoparlante → Raccogli progetto portatile** creano il progetto in una cartella vuota, con la cartella `.media` accanto, copiando e verificando i campioni senza modificare gli originali. I file identici sono salvati una volta: due file con lo stesso nome e contenuto diverso restano entrambi. Sposta l’intera cartella. Se un campione manca, non viene pubblicato nulla. All’apertura, campioni e plugin mancanti compaiono in un solo messaggio; **Trova** cerca nella cartella scelta e annullare non cambia i percorsi. **RICOLLEGA CAMPIONI** cerca in una cartella e sottocartelle: usa l’impronta del contenuto se disponibile, altrimenti solo un nome file univoco. I campioni non trovati restano da ricollegare. Un file `.sfz` non è un campione del progetto e non viene trattato come strumento completo. Quando un vecchio progetto può essere ricollegato solo per nome, un avviso indica che il contenuto non è verificato: ascolta il campione prima di conservare la modifica. **Annulla** richiede un arresto sicuro della raccolta o della ricerca; una raccolta interrotta conserva il progetto precedente e rimuove le copie parziali. I percorsi relativi dei campioni e dei preset devono restare nella propria cartella; i campioni esterni possono essere salvati con percorso assoluto. I plugin esterni non vengono copiati: occorre installarli sul computer di destinazione.

### Mixer: gruppi e mandate

<p align="center"><img src="images/guide_buses.png" alt="Mixer: gruppi e mandate" width="980"></p>

Apri **BUS E MANDATE** dall’intestazione del mixer. Il pannello è sempre in primo piano, si chiude con X e si riapre al centro. Studio conserva campionatore, registrazione e gestione dei file; i controlli del mix sono nel mixer.

- Su ciascun canale **M / GA / GB** sceglie l’uscita: master diretto, Gruppo A o Gruppo B. I gruppi raccolgono le tracce instradate e hanno livello, pan, mute e solo propri.
- **A** attiva o spegne la mandata al riverbero condiviso; **B** quella al delay condiviso. Il colore acceso indica una mandata maggiore di zero. Alla prima attivazione il livello è 25%; nelle successive viene ripristinato l’ultimo livello usato in quella sessione. Il progetto salva il livello corrente, incluso zero quando è spento.
- Nel pannello scegli qualsiasi traccia e regola separatamente le due percentuali. **A - RIVERBERO** e **B - DELAY** sono i ritorni effetti, distinti dai gruppi tracce A/B. I quattro bus hanno nome modificabile, livello, pan, mute e solo; i ritorni espongono anche stanza/smorzamento e tempo/feedback del delay.
- Un meter fermo mostra **Silenzio**: non sta ricevendo segnale, senza implicare necessariamente mute. Gli altri valori sono numeri in dB. Rotella e trackpad non cambiano accidentalmente i parametri.

Studio e Bus e mandate condividono superfici piatte scure, manopole, chip e un solo accento arancione. Nel sampler i parametri sono divisi in Regione/Loop, Inviluppo, Intonazione, Filtro e Slice/Sync. Le note assegnate agli slice hanno un segno arancione sulla tastiera anche prima di suonare. Registrazione e Media usano lo stesso tema.

Le quattro strip hanno un solo titolo modificabile, Pan a manopola, fader e meter verticali allineati in basso e pulsanti **M / S**. Arancione distingue i ritorni effetti e i valori attivi. I ritorni A e B sono sempre catene di effetti modificabili, già pronte con **Riverbero** su A e **Tempo Delay** su B: apri l’effetto per cambiarlo, aggiungine altri con **+** o sostituiscilo. Un progetto salvato con i vecchi ritorni fissi viene convertito la prima volta che apri Bus e mandate, con livelli di mandata e di ritorno invariati (Annulla ripristina i vecchi ritorni). I gruppi mantengono la stessa zona fader. Traccia, uscita e due mandate a manopola sono raccolte nel riquadro superiore.

I fader mostrano dB: **0 dB = guadagno unitario**, fondo corsa = silenzio; il doppio clic riporta a 0 dB. I valori memorizzati restano lineari e non vengono modificati aprendo o aggiornando il pannello. Il numero sotto il meter è il livello audio misurato, distinto dalla posizione del fader. Il Pan mostra **C** al centro e **L/R** in percentuale: puoi digitare **L25**, **R25** o **C** nel valore. Tutti i valori sotto le manopole e i fader restano modificabili.

Le mandate seguono livello e gruppo della traccia; il master controlla anche i ritorni. Per ascoltarli usa il Play del brano o la tastiera della traccia: aprendo Bus e mandate termina l’ascolto isolato e asciutto del campione. Non parte automaticamente il brano. Routing, mandate e controlli bus sono annullabili e non modificano il MIDI. Export e ascolto conservano lo stesso percorso audio; gli stem includono il contributo dei propri effetti condivisi.

### Navigazione e selezione

- **Rotella sul righello** o **Ctrl/Cmd + rotella** sopra clip/note: zoom attorno al puntatore. La timeline si ingrandisce fino ai passi da 1/32, la griglia SNAP più fine. **+ / −** usa il centro della vista. L’editor MIDI ha anche lo slider ZOOM.
- **Rotella** scorre in verticale; **Maiusc + rotella** e i gesti orizzontali del trackpad scorrono in orizzontale. Potenziometri e fader, nel mixer, nell’inspector e nei pannelli strumento, ignorano la rotellina: scorrendo sopra di essi si muove la vista, i valori si cambiano solo cliccando e trascinando. Nell’arrangiamento puoi trascinare con il **tasto centrale** sui due assi. La navigazione manuale disattiva SEGUI; riattivalo per seguire la riproduzione.
- **ZOOM SELEZIONE / Z** inquadra i clip selezionati. Nell’editor MIDI, **Z** inquadra le note selezionate oppure tutto il clip. **ADATTA BRANO / F** torna all’intero arrangiamento.
- **LOOP SELEZIONE / Ctrl/Cmd + L** imposta i locatori sui clip selezionati. Nell’editor usa le note selezionate oppure il clip intero. È annullabile e cambia soltanto la riproduzione.

### Trasporto e tempo (in alto)

| Controllo | Cosa fa |
|---|---|
| **⏮ ▶/❚❚ ■** | Torna all’inizio, play / pausa, stop. La barra spaziatrice fa play / pausa. |
| **TEMPO** | Cambia la velocità dell’intero brano. Normalmente usa il range del genere; i brani IA con tempo libero consentono 30–300 BPM. Le battute e le note restano uguali, cambia la durata in minuti. |
| **Posizione** | Battuta : beat / lunghezza del brano in battute, accanto al titolo TRASPORTO. |
| **LOOP** | Ripete la zona impostata; LOOP CLIP ripete la parte scelta nell’editor. |
| **CLICK** | Metronomo durante l'ascolto (mai nell'export); come il tasto **C**. |

L'inspector raggruppa **traccia**, **suono**, **volume/pan** e **clip selezionato** in riquadri compatti. Strumento interno, sample e plugin condividono una riga; il pulsante tastiera compare quando è caricato uno strumento esterno; gli editor degli effetti si aprono dalle rispettive righe in EFFETTI. Mute, solo, blocchi, modifica MIDI, rigenerazione e loop conservano azioni e undo. Trascina il bordo per ridimensionarlo; il doppio clic ripristina 248 px.

### Battute e tempo trascorso

Clicca sul **numero di posizione o sulla piccola indicazione delle battute**, accanto al metronomo. Il trasporto alterna **battute.beat.tick** e **minuti:secondi.millisecondi**; in modalità tempo, sotto compare in grigio il **tempo residuo**. Per durate superiori a un’ora viene mostrata anche l’ora.

**Durata obiettivo** sta nella barra dell’arrangiamento, dopo la durata del brano e prima di **NUOVO ARRANGIAMENTO**. Scrivi un orario come 3:30, oppure lascia quel campo vuoto per disattivarla. **Tolleranza** è lo scarto ammesso in secondi, cinque per default; scrivi 0 per la lunghezza esatta. La durata del brano diventa verde se è dentro quell’intervallo, ambra se il brano è troppo corto e rossa se è troppo lungo. Il tempo che resta nel trasporto è solo la posizione di riproduzione, non questo confronto. Un segno sull’arrangiamento indica l’obiettivo. Con un obiettivo, **GENERA BRANO** e **NUOVO ARRANGIAMENTO** costruiscono la forma su quella durata: le sezioni crescono o si accorciano di frasi intere, e il tempo si sposta di poco, nel range del genere, solo se le frasi non bastano. Lascia il campo vuoto per far scegliere la lunghezza al generatore. Modificare l’obiettivo non riscrive un brano già fatto. I progetti precedenti si aprono con cinque secondi di tolleranza e senza obiettivo.

Anche il righello dell’**arrangiamento** passa dai numeri di battuta ai tempi del brano, calcolati sul BPM corrente. Le linee continuano a seguire battute e beat: **metrica, snap, note, loop e automazioni non cambiano**. Il piano roll mantiene i propri riferimenti musicali. Il tempo segue la posizione nella canzone, quindi torna indietro quando il loop ricomincia. Clicca di nuovo per tornare alle battute; la scelta è ricordata nelle preferenze locali.

Il brano usa **4/4**: una battuta contiene quattro beat. L’indicazione nel trasporto non è un selettore di metro.

### Progression, Harmony & Scales e Groove

**Tonalità e scala sono una sola scelta per tutto il brano.** Piano, basso, archi, chitarra e lead usano lo stesso giro. Non serve collegare i singoli strumenti con LINK.

| Controllo | Cosa fa |
|---|---|
| **Tonalità / Scala** | La fondamentale e il modo del brano. Sono in alto, accanto al tempo. |
| **PROGRESSIONE** | Sceglie un giro dalla libreria di Fase Groove Piano. Alcuni giri impostano anche la scala adatta. |
| **NUOVI ACCORDI** | Prepara un altro giro di gradi nella scala scelta. |
| **MODIFICA ACCORDI** | Cambia ogni accordo: grado della scala oppure maggiore, minore o dominante su una fondamentale cromatica. Da 1 a 8 accordi, con durata condivisa. |
| **Estensioni / Voicing** | Il colore degli accordi e la disposizione delle note del piano: Estensioni applica subito il cambiamento alle parti armoniche sbloccate. |
| **DENSITÀ** | Da poche note a un groove più fitto. |
| **SWING** | Sposta i sedicesimi alternati: da dritto a più shuffle. |
| **FEEL / UMANIZZA** | Come sono suonate le note: a 0 % sulla griglia del groove, salendo con il tempo, la dinamica e il tocco di un musicista. Le note e la cassa non cambiano, e tornando al valore di prima il brano è identico. |

Il **tempo** cambia subito la velocità di ascolto. Le altre scelte preparano la prossima generazione: le note che hai già scritto restano al loro posto finché non le applichi.

Nel pannello di uno strumento, **APPLICA TRACCIA** o **APPLICA CLIP** applica i suoi parametri mantenendo la variante del groove. I pulsanti **NUOVO** nell'arrangiamento scelgono invece un'altra variante.

> Dopo aver cambiato tonalità o giro, rigenera insieme gli strumenti interessati. Una parte bloccata conserva le sue note, anche se il resto del brano cambia armonia.

### Le tracce: piano esteso, basso, archi e batteria

Le prime tredici tracce sono i pezzi della batteria: **Kick, Snare, Clap, Rim, Closed hat, Open hat, Ride, Shaker, Tambourine, Conga, Cowbell, Tom, Crash**. Seguono **Bass, Piano, Strings, Guitar e Lead**. La chitarra resta tutta su una traccia.

<p align="center"><img src="images/guide_piano.png" alt="Piano" width="900"></p>

Premi **INSTRUMENT PANEL** nell’inspector o la **rotella** della traccia per aprire una finestra separata e ridimensionabile. Il brano o il piano roll restano visibili e la riproduzione continua. In alto scegli con cosa ascoltarlo; sotto trovi groove, feel, esecuzione e fill. **EDIT MIDI** apre le note; **< ARRANGIAMENTO** torna al brano.

| Strumento | Da dove partire |
|---|---|
| **Piano** | Groove, gate, registro e strum; poi movimento, linea in alto e range per rifinire la mano destra. |
| **Bass** | La linea di basso e il suo feel: classico, sub o sub con spazi sul beat. |
| **Strings** | Lo stile degli archi: un sostegno lungo o una parte più ritmica. |
| **Batteria** | Soltanto il pezzo scelto: groove, dinamica, nota MIDI e posizione rispetto al beat. |
| **Guitar** | Pennate, let ring, spazio per la band, anticipi e mixer delle dodici righe. |
| **Lead** | Motivi monofonici, risposte, arpeggi e passaggi; ritardo attacco, quattro timbri synth e mixer delle dodici righe. |

**Estensione delle note del Piano (Armonia e scale):** trascina il cursore sinistro per la nota più bassa degli accordi e quello destro per la più alta. Entrambi seguono il mouse; il tratto evidenziato mostra l’intervallo consentito. Il MIDI del Piano sbloccato si aggiorna subito. ANNULLA ripristina l’intervallo e le note precedenti.

I cursori **VOLUME** delle parti della chitarra regolano il suono guida; **LEVEL** della parte scelta cambia le dinamiche MIDI alla generazione. I mute delle parti agiscono anche sull’ascolto delle note già scritte. L’esportazione MIDI conserva le note del clip.

Le finestre **VST** e **INSTRUMENT PANEL** restano in primo piano fino alla chiusura manuale. Ogni riapertura le centra sullo schermo.

#### Lead

<p align="center"><img src="images/guide_lead.png" alt="Lead" width="900"></p>

Lead usa lo stesso motore melodico e i quattro timbri synth guida di [Fase Groove Lead](https://github.com/wsx79/fasegroovelead). Le dodici corsie generano una sola voce melodica: i passaggi seguono tonalità e scala condivise, le note forti seguono gli accordi, anche con durata di mezza, una, due o quattro battute. Groove, densità, nuovo riff/feel, ordine A–D, fill, variazioni, livelli, mute, timing e ottave funzionano come nello strumento originale. ATTACK DELAY è in millisecondi; PLAYING offre motivi tenuti, registro alto e anticipi armonici. Lead ha editor MIDI intonato, sample/VST/AU, effetto, automazioni e stem propri. L'export usa il canale melodico 5, separato dalla batteria.

**Ottava generale** sposta tutta la melodia Lead da −2 a +2 ottave, mantenendo le ottave delle singole corsie. Il valore viene salvato nel progetto e usato anche per MIDI e audio esportati.

I progetti precedenti con diciassette tracce si aprono con Lead vuoto aggiunto in fondo. Anche i progetti con meno tracce vengono migrati: le parti salvate conservano la propria assegnazione e gli slot mancanti restano vuoti e muti. ID delle tracce, note, plugin, mix e automazioni restano intatti. Rigenera esplicitamente Lead per aggiungere la melodia a un vecchio brano; le modifiche MIDI manuali restano libere come negli altri strumenti intonati.

### Suoni per genere

Il genere prepara anche suoni, kit, timbro, voicing e bilanciamento dei motori interni. Il basso guida resta al centro e asciutto; chitarra e archi lasciano spazio al tema per frasi. Campioni e VST personali conservano assegnazione e mix. Le scelte preparano la prossima generazione MIDI; i controlli audio cambiano subito. I vecchi progetti conservano i preset memorizzati finché non scegli nuovamente il genere. Vedi [suoni e ruoli per genere](https://github.com/wsx79/fasegroovearranger/blob/main/docs/GENRE_SOUND.md).

#### Piano: vista estesa

Le schermate mostrano la lingua inglese; i nomi dei comandi qui sotto seguono la lingua italiana.

Il piano usa i pannelli affiancati della vista estesa: Armonia e scale, Circolo delle quinte, Groove e Suono guida. Sotto trovi Ritmo/Dinamica ed Esecuzione. Tonalità, scala e trasporto restano nella barra della DAW. Il menu **ESTESA** porta direttamente alle sezioni.

Trovi i **rivolti per accordo**, il seed del riff e del feel, **NUOVO FEEL**, pedale ed espressione CC64/CC11 (il pedale lega gli accordi tenuti fino al prossimo colpo e si alza dove cambia l’armonia; stoccate, pause e stop restano asciutti), ordine e blocchi A–D, griglia di 32 step e cursori della dinamica. Clicca uno step per scegliere pausa, nota, accento, ghost, anticipo o tenuto. Trascina il cursore per la dinamica; doppio clic torna al valore automatico. **RND PIANO** cambia il ritmo rispettando i segmenti bloccati; **DINAMICHE CASUALI** cambia solo le dinamiche.

**DNA**, **MORPH**, **A/B**, **VARIANTS** e il **CIRCOLO DELLE QUINTE** usano gli strumenti musicali originali. I risultati preparano i parametri: APPLICA TRACCIA / APPLICA CLIP scrive le note. A e B permettono anche l'ascolto del clip con due voicing: ANNULLA annulla la prova. IMPORTA MIDI stima accordi e ritmo; verifica il risultato prima di rigenerare. **LEARN** apprende un accordo quando rilasci tutti i tasti, dopo aver scelto l'ingresso MIDI.

Da **MODIFICA ACCORDI → Ogni accordo** imposti la durata armonica condivisa: mezza, una, due o quattro battute. Il pump del suono guida offre frequenza, rilascio e sorgente **Tempo / MIDI della cassa**. Quest'ultima segue le note della traccia Kick; non è un ingresso audio esterno.

Da **OPZIONI → IMPOSTAZIONI → Lingua** scegli italiano, inglese, spagnolo, francese, tedesco o portoghese. I suggerimenti dei controlli si attivano e disattivano nello stesso pannello. Entrambe le preferenze restano sul computer; i manuali completi sono disponibili in italiano e inglese.

I pannelli mostrano solo i controlli usati dalla modalità scelta: le linee di basso nominate e i pad di archi indipendenti nascondono griglia e strumenti ritmici del piano. Scegliendo un basso o gli stabs degli archi che seguono la griglia, gli strumenti tornano disponibili. Tono ed effetti guida compaiono solo con lo strumento interno; gain, pan, mute, solo e assegnazione del suono restano nella barra della traccia.

#### Suono guida, campione o VST

| Pulsante | Cosa scegli |
|---|---|
| **BUILT-IN** | Torna al suono guida. Piano e basso hanno i sette timbri di tastiera; archi, quattro chitarre e quattro kit hanno i loro suoni. |
| **CARICA CAMPIONE** | Un tuo WAV, AIFF, FLAC o OGG, fino a 30 minuti e 512 MiB decodificati per file. Il campione resta sul disco; il progetto ne ricorda il percorso. Il browser dei campioni (**B**) fa lo stesso con ascolto e trascinamento. |
| **CARICA VST3 / AU** | Apre il browser dei plugin. I motori FaseGroove sono il primo gruppo; gli altri plugin sono divisi per produttore. Ricerca, preferiti e recenti funzionano come nel browser dei groove. Un clic carica uno strumento o un effetto in insert. |
| **APRI VST / icona tastiera** | Apre direttamente l’editor dello strumento caricato. Per gli effetti usa il pulsante editor della relativa riga in **EFFETTI**. |

**Catena effetti.** Nel riquadro **EFFETTI** dell’inspector, **+** apre il browser filtrato sugli effetti VST3/AU. Puoi aggiungerne fino a **otto**, elaborati dall’alto verso il basso prima di volume/pan, gruppi e mandate. Ogni istanza ha bypass, editor, doppio clic sul nome per rinominarla e menu per sostituire, spostare, automatizzare o rimuovere. Trascina la presa a sinistra per riordinare. Il nome originale resta nel menu; **Usa nome originale** rimuove il soprannome. **FX** nel mixer apre la stessa catena in una finestra compatta, legata alla traccia anche cambiando selezione. Resta in primo piano fino alla chiusura e si riapre al centro. Caricare un nuovo effetto apre subito il suo editor centrato; riaprire un progetto non apre automaticamente gli editor. Bypass e Annulla/Ripristina del mixer evitano acquisizioni dello stato nativo durante la riproduzione e mantengono le modifiche indipendenti fatte nell’editor del plugin. Riordino e rinomina conservano i destinatari delle automazioni; rimozione o sostituzione con un plugin diverso eliminano soltanto le curve dell’istanza coinvolta. Undo ripristina plugin, stato e curve. I progetti precedenti migrano l’insert nel primo slot. I progetti con catena, nuovi stati VST/AU o automazioni native usano il formato 4 e richiedono questa versione dell’app: conserva una copia prima di sovrascrivere un progetto precedente. Le code dichiarate dagli effetti sono incluse nell’export, fino a 120 secondi. Il master ha una propria catena insert, accessibile dal mixer o dalla barra master compatta. Gli insert esterni sui bus di gruppo/mandata e il sidechain audio esterno non sono previsti.

**Catalogo dei plugin.** Apri **OPZIONI → IMPOSTAZIONI → PLUGIN…** per vedere le cartelle standard, scegliere una cartella personale e ripetere la scansione. Sono incluse le sottocartelle e le cartelle collegate, evitando duplicati e percorsi circolari. Sono supportati VST3 su Windows/Linux e VST3/AU su macOS; i plugin VST2 `.dll` non sono inclusi. Windows cerca nelle cartelle Common Files/VST3 di sistema e Programs/Common/VST3 dell’utente; macOS nelle cartelle Audio/Plug-Ins/VST3 di sistema e dell’utente; Linux in `~/.vst3`, `/usr/lib/vst3` e `/usr/local/lib/vst3`. Su macOS compaiono anche le Audio Units registrate dal sistema operativo: installa i bundle `.component` nelle cartelle Components standard tramite l’installer del produttore.

La prima scansione parte automaticamente. A ogni avvio successivo vengono ricontrollate in background le cartelle standard e l’unica cartella personale; il KnownPluginList salvato è disponibile subito da **CARICA VST3 / AU**. Il nome indica Strumento o Effetto e il formato. I bundle VST3 nuovi o aggiornati vengono verificati di nuovo; quelli invariati usano il catalogo. I plugin rimossi spariscono dalla lista, mentre le assegnazioni nei progetti restano ricollegabili. **APRI FILE VST3…** permette ancora la scelta diretta di un bundle.

**SCANSIONA** nel browser o nelle impostazioni forza una scansione completa, anche dei file invariati. È il comando da usare dopo aver aggiunto plugin a un contenitore già presente. All’avvio rimane la verifica rapida con cache; **RIPROVA ERRORI** controlla soltanto i file precedentemente scartati.

**Waves e WaveShell.** I plugin Waves sono esposti tramite un file `WaveShell…vst3`, normalmente in `C:\Program Files\Common Files\VST3`. La cartella Waves `Plug-Ins V…` e i singoli `.bundle` sono contenuti del produttore: non vanno spostati o caricati come VST3 indipendenti. Lo scanner enumera i plugin contenuti nel WaveShell; per i WaveShell e i contenitori già riconosciuti con più plugin concede fino a 10 minuti invece del minuto dei file ordinari. Puoi sempre annullare. Le vecchie cache WaveShell vengono ricontrollate una volta dopo l’aggiornamento. I Waves disponibili soltanto come VST2 `.dll` restano esclusi; Waves da V15 non distribuisce più VST2. Controlla installazione e licenza con Waves Central; [istruzioni ufficiali Waves](https://www.waves.com/support/how-to-use-waves-plugins-when-using-custom-vst-folder). La scansione interroga la factory nativa del contenitore, anche se il manifest descrive soltanto il wrapper. Dopo l’aggiornamento le vecchie cache WaveShell vengono ricontrollate una volta in background. Per l’avvio, gli hash dei file duplicati sono riutilizzati dalla cache; gli hash mancanti vengono calcolati dal worker, senza leggere interi binari nel thread grafico. Finché una copia non è verificata, può restare visibile separatamente.

**REPORT SCANSIONE** nelle impostazioni apre l’elenco dei contenitori riconosciuti, dei plugin al loro interno e dei file scartati. Per gli errori distingue tempo scaduto, processo non avviato, scansione annullata/interrotta, codice di uscita e assenza di descrizioni compatibili. Salva anche una copia locale `ScanReport.txt`, nel percorso indicato in fondo alla finestra: puoi usarla per segnalare i problemi. Il report non legge il catalogo di altre DAW e non può identificare plugin installati fuori dai percorsi configurati. Formati, architetture e duplicati possono produrre conteggi diversi fra applicazioni. Non vengono inviati dati a servizi esterni.

La verifica dei plugin avviene in un processo separato, con un limite di tempo. I controlli falliti o interrotti vengono saltati e conteggiati; **RIPROVA ERRORI** li verifica nuovamente. **ANNULLA** interrompe la scansione in corso. La scansione conserva tracce, MIDI e assegnazioni degli strumenti. Catalogo e preferenze delle cartelle sono locali al tuo account. Durante l’ascolto i plugin nativi continuano a girare nel processo dell’app; l’isolamento riguarda la ricerca.

**GAIN, PAN, MUTE e SOLO** appartengono alla traccia. **TIMBRO, RIVERBERO, CHORUS e PUMP** cambiano soltanto il suono guida; per il suono del tuo VST usa i suoi comandi. I parametri di groove continuano a scrivere il MIDI che gli arriva.

Per un campione intonato, la radice iniziale è MIDI 60. Per la batteria è la nota del pezzo. **Tasto destro sul nome → Radice campione** la cambia. È un campione trasposto sulle note della traccia, non una libreria multisample.

**MIDI Learn:** dopo otto accordi ricomincia dal primo slot mantenendo la progressione completa. Nel **Voicing Coach**, il pulsante **APPLICA A / APPLICA B** indica la scelta corrente; cambiare un menu aggiorna subito la scelta, anche dopo un confronto in ascolto.

### Piano roll e griglia ritmica

**ASCOLTA CLIP**, con icona Play nella barra del piano roll, riproduce in loop soltanto il clip selezionato sulla sua traccia. Premi **FERMA CLIP** per interromperlo. Puoi modificare le note durante l’ascolto. Il comando non modifica mute/solo o i locatori del progetto; il Play principale torna alla riproduzione completa.

A trasporto fermo, inserire o selezionare note ne fa sentire un breve preascolto sul suono assegnato alla traccia, con volume, pan ed effetti correnti. Il preascolto non avvia il brano e non viene registrato come nuova esecuzione MIDI; si arresta automaticamente. Durante Play o registrazione è escluso.

Fai doppio clic su un **clip**: l’editor occupa la finestra. Il menu della sezione sceglie la parte da modificare; **LOOP CLIP** la ripete mentre lavori. Ogni editor mostra soltanto la sua traccia. Per i pezzi della batteria c'è una sola riga.

| Azione | Risultato |
|---|---|
| **Clic nel vuoto** | Aggiunge una nota sulla griglia. |
| **Trascina una nota** | La sposta nel tempo; nel piano roll intonato cambia anche l'altezza. |
| **Bordo destro della nota** | Cambia la durata delle note intonate e dei colpi Drums. |
| **Alt + trascina in verticale** | Cambia la dinamica, senza spostare la nota. |
| **Shift + clic** | Aggiunge o toglie una nota dalla selezione. |
| **Tasto destro / ELIMINA / Backspace** | Elimina la nota. Nelle lane della chitarra, il tasto destro elimina il gesto di pennata. |
| **Ctrl/Cmd + A** | Seleziona tutte le note del clip. |
| **QUANTIZZA** | Allinea alla griglia scelta: 1/4, 1/8, 1/16 o 1/32. |
| **−12 / +12** | Sposta le note intonate di un'ottava. |
| **VEL** | Cambia la dinamica della selezione; senza selezione, quella delle note nuove. |
| **COPIA / INCOLLA, Ctrl/Cmd + C / V** | Copia le note selezionate o tutto il clip. Incolla al cursore sulla griglia interna al clip; se il cursore è altrove, parte da zero. Conserva le distanze fra le note. Se la frase non entra, allunga prima il clip. |
| **Ctrl/Cmd + X / D** | Taglia le note selezionate / le duplica subito dopo la frase selezionata, conservando le distanze. La copia deve entrare interamente nel clip. |
| **Sinistra / Destra** | Sposta la selezione di uno step; Maiusc usa una battuta. Ai bordi del clip il gruppo si ferma insieme. |
| **Su / Giù** | Traspone le note intonate di un semitono; Maiusc usa un’ottava. La batteria conserva la nota assegnata. Nelle lane della chitarra sposta la selezione di una corsia. |

Nei **Drums**, trascina il bordo destro del colpo per cambiarne la durata MIDI. I colpi scritti a mano partono dalle durate del generatore: il **Crash** usa due beat. Suoni guida e campioni Drums completano la propria coda naturale anche con note corte; i VST ricevono la durata MIDI scelta.

Quantise e trasposizione lavorano sulla selezione; senza selezione, su tutto il clip. Lo **ZOOM** ingrandisce i dettagli nel tempo. **Esc** torna all'arrangiamento.

**IMPORTA MIDI** sostituisce le note del clip scelto. Trascinando un `.mid` su una riga della timeline usi il clip sotto il puntatore; su una corsia vuota si crea un clip in quel punto. Trascinando un campione cambi lo strumento della riga di destinazione. Questi trascinamenti non spostano la testina né interrompono la riproduzione. Il tempo del progetto resta quello dell'Arranger. Nel kick o in un altro pezzo di batteria, le note importate vengono assegnate al solo pezzo scelto. **ANNULLA** recupera il clip precedente.

### Parte di chitarra e mixer

<p align="center"><img src="images/guide_guitar.png" alt="Le dodici lane della chitarra" width="900"></p>

La chitarra si modifica come in Fase Groove Guitar: **dodici modi di suonare lo stesso accordo, tutti nella stessa traccia**.

| Riga | Cosa suona |
|---|---|
| **DOWN / UP** | Pennate giù sull'accordo e pennate su sulle corde acute. |
| **STAB / CHANK** | Accordi corti e chop funk molto brevi. |
| **SCRATCH** | Il colpo stoppato, per riempire gli spazi ritmici. |
| **SLIDE / SWELL** | Slide verso l'accordo e ingressi in crescendo. |
| **ARP / LICK** | Una corda alla volta e frasi sull'accordo. |
| **OCTAVE / POWER / ROOT** | Ottave, power chord e fondamentale sulle corde basse. |

Clicca nella lane per aggiungere una pennata sull'accordo della battuta. Le sue note si selezionano e si spostano insieme. **NOTE / RIGHE** passa al piano roll quando vuoi intervenire su una singola nota.

#### Chi porta avanti il giro?

**VOCE PRESENTE** nella barra principale arrangia per una voce che aggiungerai poi in un’altra DAW (nessuna voce viene generata): nelle strofe la lead e la chitarra solista rispondono tra le frasi del cantante (dalla seconda strofa anche le tastiere, o la chitarra); nei drop l’hook suona nelle battute lasciate libere; tastiere, archi e chitarra cambiano il rivolto delle note alte sotto la zona di presenza della voce (la nota più alta scende di un’ottava dentro l’accordo, oppure viene tolta se sfregherebbe con una nota che sta già suonando). Mentre il cantante canta, piano e chitarra restano anche sotto il Mi5; nelle battute libere ci tornano. Clic destro per scegliere dove canta il cantante: **Frasi di lunghezza variabile** (la scelta dei progetti nuovi: da una a tre battute per frase, poi un respiro, con l’ottava battuta sempre libera e la seconda strofa diversa dalla prima; il menu elenca le battute da cantare nella sezione selezionata), **Battute 1-2 ogni 4**, **Battute 3-4 ogni 4**, **Battute 1-4 ogni 8** o **Dove canta la voce importata** (dopo ARRANGIA DALLA VOCE).

**ARRANGIA DALLA VOCE** (menu ▾ di GENERA) adatta il brano a una voce importata: trascina il WAV della voce (una guida o un a cappella, al tempo del brano) su una traccia audio, seleziona la traccia e scegli il comando. Ogni volta (e con RIGENERA sulla traccia della voce) esce una versione nuova: altri accordi che reggono la melodia e nuove parti per le tracce non bloccate. L’arranger trova le note cantate, la tonalità e le battute in cui la voce canta, poi:
- imposta la tonalità del brano; in ogni sezione in cui la voce canta almeno due battute scrive quattro accordi (uno per battuta, ripetuti) che contengono la melodia: contano di più le note sul battere e quelle lunghe, ed evita le note a un semitono sopra una nota dell’accordo;
- attiva VOCE PRESENTE seguendo le frasi reali: la lead e la chitarra solista rispondono solo nelle battute lasciate libere dalla voce;
- rigenera piano, basso, archi, chitarra e lead sui nuovi accordi (batteria e tracce bloccate restano). È un solo passo di annulla; la traccia della voce non viene modificata.
Legge una voce alla volta: un brano già mixato o una voce raddoppiata danno meno note. Il messaggio indica tonalità, note trovate e sezioni cambiate.

Lo stesso menu ha altri quattro comandi per la traccia audio selezionata (ognuno è un solo passo di annulla):
- **VOCE IN MIDI**: la melodia cantata su una nuova traccia MIDI (con la sua timeline), da esportare in un’altra DAW o da raddoppiare con uno strumento.
- **GROOVE DALL'AUDIO**: tempi e accenti degli attacchi dell’audio (un loop di batteria, una percussione o un brano intero) su ogni sedicesimo della battuta guidano le parti generate; gli spostamenti sono misurati rispetto ai battiti dell’audio stesso. È lo stesso groove di ESTRAI GROOVE nel campionatore, senza dover prima affettare.
- **ACCORDI DALL'AUDIO**: tonalità e quattro accordi per sezione (uno per battuta, ripetuti) dalle altezze di un loop armonico o di un brano; la band viene rigenerata su di essi.
- **FORMA DAL BRANO DI RIFERIMENTO**: importa un brano di riferimento al tempo del progetto (rileva prima il suo BPM): la sua tonalità e la sua forma, in blocchi di 8 battute secondo l’energia (intro, main, breakdown, build-up, drop, outro), sostituiscono le sezioni del brano e viene generato un nuovo brano su di esse.

**CHITARRA SOLISTA** nella barra principale cambia i ruoli senza aprire il motore. Lo stesso comando resta nel pannello e nell’editor della chitarra. Con **SOLISTA** attivo, la chitarra porta il groove e il piano lascia spazio, con accordi e risposte di accompagnamento. Piano e chitarra vengono aggiornati rispettando i blocchi. **ANNULLA** torna ai ruoli precedenti.

<p align="center"><img src="images/guide_mixer.png" alt="Il mixer della chitarra" width="900"></p>

Nel mixer, le dodici righe sono affiancate: **livello, ottava, mute, quota di swing e push/pull**. Il push/pull è in millisecondi: negativo anticipa, positivo ritarda.

> Per lasciare spazio al basso, prova **Room for band**. Per una chitarra più percussiva, accorcia le pennate e riduci **Let ring**. Ascolta la chitarra insieme al piano, non soltanto in solo.

### PROGETTO, annulla e ripeti

**SALVA / SALVA COME** salva un progetto `.fga`: sezioni, note, parametri, blocchi, mixer e stato dei VST. Il nome contiene **data e ora**, ad esempio `Brano_2026-12-23_18-05-42.fga`: se non le scrivi, le aggiunge Arranger. **SALVA** continua ad aggiornare lo stesso file; **SALVA COME** ne crea uno nuovo con l’ora di adesso. I campioni e i plugin restano nei loro percorsi: conserva i file usati dal brano.

Dopo aver scelto o modificato un preset nell’editor VST, usa anche **SALVA** in Arranger per memorizzarlo insieme al brano, anche se hai già salvato il preset nel plugin.

L’autosave viene programmato circa ogni minuto quando ci sono modifiche. Se stai ascoltando, registrando o esportando, aspetta il primo momento sicuro a trasporto fermo; la scrittura prosegue senza bloccare i comandi. Nello stesso momento vengono conservate fino a tre copie di recupero, separate dal file del progetto. Se Arranger non si è chiuso normalmente, all’apertura successiva puoi ripristinare quelle modifiche o scartarle. Il ripristino non sostituisce il file originale: salva solo se vuoi tenerle. Una chiusura normale non ripropone un recupero vecchio. **Icona altoparlante → Recupera autosave** apre l’ultima copia, oppure il vecchio autosave, come lavoro da salvare con un altro nome. Annulla conserva fino a quaranta passi durante la sessione.

Chiudendo l’app, aprendo un altro progetto o creando un nuovo brano, **Annulla** lascia intatta anche una registrazione in corso. Scegliendo **Salva**, se manca il nome viene chiesta la destinazione: l’azione continua solo a salvataggio riuscito. Annullare la scelta del file annulla il cambio di progetto; un errore di scrittura lascia il lavoro aperto.

I progetti accettano fino a **256 MB** e **2 milioni di note** complessive; l’import MIDI è limitato a **64 MB** e alle note ancora disponibili nel progetto. Preset e file con strutture troppo annidate o percorsi relativi esterni vengono rifiutati senza sostituire il lavoro corrente.

### Scorciatoie

| Tasti | Azione |
|---|---|
| **Spazio** | Play / pausa. |
| **Esc** | Torna all'arrangiamento dall'editor. |
| **Ctrl/Cmd + S** | Salva. |
| **Ctrl/Cmd + Shift + S** | Salva con un altro nome. |
| **Ctrl/Cmd + Z** | Annulla. |
| **Ctrl/Cmd + Shift + Z / Ctrl/Cmd + Y** | Ripeti. |
| **Ctrl/Cmd + A**, nell'editor | Seleziona le note del clip. |
| **Delete / Backspace**, nell'editor | Elimina la selezione. |
| **Home** | Cursore all'inizio. |
| **H** | Umanizza il clip. **Maiusc + H** lo quantizza e umanizza in un solo gesto. |
| **L** | Loop sì / no. **Ctrl/Cmd + L** mette in loop la selezione. |
| **C** | Metronomo sì / no (solo in ascolto, mai nell'export). |
| **B** | Browser dei campioni sì / no. |
| **I / F3** | Mostra/nasconde inspector e mixer. |
| **F / Z** | Inquadra tutto il brano / la selezione. |
| **Ctrl/Cmd + L** | Imposta il loop sulla selezione. |

Nella guida, **Ctrl/Cmd + F** porta alla ricerca. Le frecce accanto alla ricerca passano tra i risultati; **A− / A+** cambia la dimensione del testo. Clicca una schermata per aprirla più grande.

### OPZIONI: impostazioni, lingua e crediti

**OPZIONI → IMPOSTAZIONI** segue lo stesso pannello di Piano, Drums e Guitar: lingua, dimensione interfaccia, tooltip e aggiornamenti. **INFO** contiene i crediti e i pulsanti SOURCE CODE, Ko-fi, PayPal e Spotify. Audio, guida, privacy e licenze si aprono dai pulsanti aggiunti sotto le preferenze. La guida sorgente è questo documento Markdown, come nelle altre app.

<p align="center"><img src="options.png" alt="OPZIONI - IMPOSTAZIONI" width="460"></p>

> In questa guida i comandi sono indicati col nome inglese o italiano; con l’interfaccia
> nell’altra lingua trovi l’etichetta tradotta nello stesso punto. Nomi degli accordi, modi e
> groove restano invariati.

---

## 4. Esportare MIDI e audio nella DAW

| In EXPORT | Cosa ottieni |
|---|---|
| **MIDI** | Il brano multitraccia, una traccia o tutte le tracce in file separati. Comprende tempo e marker delle sezioni; non contiene i suoni. |
| **WAV** | Mix, singola traccia o tutti gli stem, stereo PCM a **16 o 24 bit** o **32 bit float** e **44,1 / 48 / 88,2 / 96 / 192 kHz**, da scegliere prima del percorso. È il formato da usare per continuare il mixaggio. |
| **MP3** | Mix, singola traccia o tutti gli stem, stereo a 320 kbps / 44,1 kHz. L'encoder è incluso. |

### Esportare un WAV o gli stem, passo per passo

1. Seleziona la traccia da esportare, oppure prepara il mix completo. Controlla il suono e i livelli con **AVVIA**, poi apri **EXPORT**.
2. Scegli **Mix completo WAV**, **Traccia selezionata WAV** oppure **Tutti gli stem WAV**.
3. Nella finestra di codifica scegli frequenza e profondità in bit. **48 kHz / 24 bit PCM** è un punto di partenza per una prova; puoi scegliere le altre combinazioni della tabella. Premi **ESPORTA**.
4. Si apre la scelta del percorso: per un mix o una traccia scegli il file; per tutti gli stem scegli la cartella principale. Arranger crea al suo interno una sottocartella dedicata con i file allineati e il TXT delle sezioni. Conferma la destinazione.
5. Ora parte il rendering: l’ascolto si ferma e compare l’avanzamento. L’audio del brano può continuare durante la sola scelta di codifica e percorso; viene sospeso durante l’elaborazione. Al termine il trasporto resta fermo; puoi riprendere con **AVVIA**.
6. Apri il WAV in un lettore o nella DAW di destinazione e verifica suono, inizio e coda. **Annulla** interrompe l’export; se stavi esportando tutti gli stem, i file già completati restano nella cartella.

I nomi dei MIDI e degli stem contengono **BPM, tonalità, data e ora**, ad esempio `15-Piano_128bpm_Db_2026-12-23_18-05-42.wav` o `Brano_128bpm_Db_2026-12-23_18-05-42.mid`. Gli stem hanno tutti la data della loro cartella. Data e ora sono anche nei nomi dei mix, dei preset e delle registrazioni. I BPM decimali sono conservati. La cartella di ogni export separato contiene anche `Arrangiamento_128bpm_Db_2026-12-23_18-05-42.txt`, con BPM, tonalità e gli intervalli delle sezioni al millisecondo: `00:00.000 - 00:30.000 Intro`, ecc. Gli orari descrivono la struttura musicale; le code audio possono proseguire oltre la fine.

Il file MIDI contiene anche tempo, metrica, tonalità, un marcatore per ogni sezione e, come testo, **genere, BPM, scala e accordi di ogni sezione**. Gli stessi dati sono nel foglio `Arrangiamento` esportato con gli stem.

L'app ricorda separatamente l'ultima cartella di export e quella di salvataggio, oltre a frequenza e bit scelti. Durante il rendering WAV/MP3 l’ascolto si ferma e il brano viene elaborato con gli **strumenti e gli effetti già caricati**. Al termine, dopo annullamento o errore, i comandi tornano disponibili e il trasporto resta fermo.

Nei WAV sono salvati anche BPM e metrica come metadati ACID e una descrizione di tempo/tonalità. I file dell'intero arrangiamento conservano le code e sono marcati come **one-shot**, evitando di imporre una lunghezza di loop errata alla DAW di destinazione. Il riconoscimento automatico del tempo dipende dal programma che li importa; BPM nel nome e TXT restano sempre disponibili.

Gli stem WAV partono tutti dall'inizio del brano, hanno la stessa durata e comprendono le code dei suoni e degli effetti. Vengono esportate solo le tracce che hanno qualcosa da suonare. Nella finestra di codifica **Stem** sceglie **Senza effetti (dry)**, che sommati danno il mix dry, oppure **Con effetti di traccia** (insert e channel strip di ogni traccia, senza mandate, master o normalizzazione), per il mix in un’altra DAW. **32 bit float** conserva l’headroom del mix; gli export a **16 bit** hanno il dither (TPDF), identico a ogni export. Il mix segue mute e solo; uno stem viene esportato anche se la sua traccia è muta e conserva gain, pan e livello master.

> Per riportare gli stem in una DAW scegli WAV: conserva il PCM senza compressione con perdita per il mixaggio successivo. MP3 è adatto all’ascolto e alla condivisione.

---

Con più di quindici tracce melodiche, il MIDI multitraccia usa una seconda porta per mantenere separati i canali. Le corsie Drums condividono il canale GM 10. Se il programma di destinazione ignora le porte MIDI, esporta le tracce in file separati.

## 5. Usare gli strumenti in tempo reale

Il pulsante con la tastiera sotto l’ingranaggio apre direttamente lo strumento della traccia. Ogni effetto si apre dalla propria riga. Gli editor di più strumenti ed effetti possono restare aperti insieme; chiuderne uno lascia visibili gli altri. La riapertura di una finestra chiusa la centra di nuovo.

Arranger ospita direttamente gli strumenti: seleziona la traccia e usa **SUONO GUIDA / BUILT-IN**, **CAMPIONE** oppure **VST / AU** nel riquadro **ASSEGNAZIONE SUONO** dell’inspector. Con **VST / AU** scegli lo strumento nel browser; il nuovo editor si apre subito. Per riaprirlo premi il pulsante con la **tastiera**, sotto l’ingranaggio. Premi **▶** per ascoltare le note del progetto.

Il tempo e la posizione sono quelli del brano; non servono LINK o SYNC DAW tra i motori interni.
Per continuare in un’altra DAW usa il MIDI o gli stem del capitolo 4.

### Salvare e verificare i preset dei plugin

Quando il plugin salva un preset completo nel formato riconosciuto, Arranger ripristina quello stato nativo senza sovrascriverlo con la fotografia aggiuntiva dei parametri. Gli altri formati mantengono il comportamento di compatibilità precedente.

1. Apri il progetto nella versione aggiornata di **Arranger** e seleziona una traccia con uno strumento **VST3 / AU** assegnato. Per questa prova usa una copia del progetto.
2. Apri l’editor dello strumento con il pulsante **tastiera** nell’inspector. Scegli un preset riconoscibile e, se vuoi verificare anche i parametri, modifica un controllo del plugin. Ascolta la parte per riconoscere il suono.
3. In **Arranger** premi **SALVA COME** e assegna un nuovo nome al progetto `.fga`. Il salvataggio del preset dentro il plugin è distinto dal salvataggio del progetto: conserva anche quest’ultimo dopo le modifiche.
4. Chiudi il progetto e riapri la copia appena salvata. Apri di nuovo l’editor del plugin: controlla il preset e il parametro modificato, poi premi **AVVIA** per confrontare il suono.
5. Con quella traccia selezionata usa **EXPORT → Traccia selezionata WAV**, scegli ad esempio **48 kHz / 24 bit PCM**, conferma il percorso e ascolta il WAV esportato.

Questa procedura verifica il ripristino del preset e dei parametri nella tua installazione. Se il suono non corrisponde, conserva il progetto originale e la copia di prova; annota se cambia il preset mostrato, se cambia un parametro o se il plugin resta muto. Un preset assente da un vecchio salvataggio non può essere ricostruito dal solo nome della traccia: scegli nuovamente il suono desiderato e salvalo nella copia del progetto.

---

## 6. Costruire un brano: intro, break, drop

### Techno ed Electro House

Techno ed Electro House usano generatori dedicati per batteria, basso e lead. La rigenerazione varia le figure ritmiche, i motivi e le risposte; Electro dispone di otto progressioni minori e swing sui controtempi. Techno mantiene il kick in quarti e alterna droni o vamp di due accordi in Dorico, Eolio e Frigio. Intro e outro seguono gli ingressi adattati alla durata della sezione. Piano e chitarra forniscono parti d’appoggio dedicate; gli archi restano assenti dalla generazione automatica. Richiedendo esplicitamente i motori originali si usa il vocabolario condiviso Dance Stabs. Le note già salvate cambiano soltanto quando rigeneri.


**NUOVO ARRANGIAMENTO** cambia la struttura riutilizzando il MIDI già presente nelle sezioni corrispondenti: conserva note, dinamiche, timbri, effetti, BPM e armonia. Se una sezione diventa più lunga, ripete la parte; se si accorcia, conserva la sorgente del loop. Le tracce con timeline indipendente e quelle MIDI scritte a mano restano nelle loro posizioni. Per scrivere nuove note usa **GENERA BRANO**. La durata deriva dalle sezioni del genere, dai cicli armonici completi e dallo sviluppo del groove. Un motivo più lungo o in evoluzione ha spazio per completarsi; un groove denso può rispondere prima. Non esiste un obiettivo fisso in minuti.

**Struttura del brano.** Nel menu accanto a **GENERA BRANO**, **STRUTTURA DEL BRANO** offre tre durate pronte: **Radio** 3:30, **Brano intero** 6:00 e **Versione estesa** 7:30. Rifanno la forma con le note che hai già, come NUOVO ARRANGIAMENTO, e impostano la durata obiettivo. **Salva questa struttura...** conserva tipo, nome, battute ed energia delle sezioni: la ritrovi in ogni progetto sotto **LE TUE STRUTTURE**, senza accordi né note. Quando ne applichi una si attiva **TIENI QUESTA STRUTTURA NEI NUOVI BRANI**: GENERA BRANO scrive musica nuova lasciando sezioni e lunghezze come sono. Puoi attivarla anche su una forma costruita da te. Tracce e clip bloccate vanno prima sbloccate.

**Variazione tra le sezioni.** Nello stesso menu scegli quanto strofe e drop successivi si allontanano dai primi. **50 %** è il brano come viene scritto. **25 %** fa riprendere alle sezioni successive la prima dello stesso tipo, accordi compresi, ma lascia all’ultimo drop le sue note; **0 %** riprende anche l’ultimo. La batteria tiene sempre la sua ultima frase, che porta alla sezione dopo. **75 %** dà alle sezioni successive un altro accompagnamento di piano e chitarra, **100 %** anche di basso, shaker e conga; melodia e cassa restano. Le parti che stonerebbero di un semitono con il resto non cambiano. Il brano scritto resta sempre nel progetto: tornando a 50 % lo ritrovi nota per nota. Una clip o una sezione rigenerata da sola resta come l’hai scelta, e i clip bloccati non cambiano.

In fondo allo stesso elenco, **Solo batteria**, **Solo accompagnamento** e **Solo Lead** danno a ogni gruppo il suo livello; **Come il brano** lo riporta con gli altri. L’accompagnamento riprende gli accordi della prima sezione solo se il Lead ci sta sopra, e la cassa non cambia mai.

**ACCORDI SEMPRE PULITI SOTTO IL LEAD** toglie o accorcia le note di piano e chitarra che terrebbero un semitono, o una nona minore, contro la melodia. Restano sempre almeno due note per accordo, e restano le sospensioni che si risolvono. È attivo nei brani nuovi; togli la spunta e gli accordi tornano completi. Le note scritte da te non vengono toccate.

| Parte | Come usarla |
|---|---|
| **Intro** | L’ingresso appartiene alla struttura del genere. Frasi complete, entrate e sviluppo degli strumenti tengono conto delle transizioni tra brani; le prime frasi lasciano spazio al mixaggio, poi entrano progressivamente accordi, basso e altri strumenti. |
| **Main** | Il groove principale. Qui fai riconoscere il giro e il suono del brano. |
| **Breakdown** | Un respiro: cambiano gli spazi e il ruolo degli strumenti. |
| **Build-up** | Una salita verso la ripartenza, nei generi che la prevedono. |
| **Drop** | Il ritorno del groove pieno. Non deve per forza suonare identico alla prima parte. |
| **Outro** | Gli strumenti escono progressivamente dentro la sezione; l’ultima frase ritmica permette il passaggio al brano successivo. Nessuna parte per il mixaggio viene aggiunta fuori dalla canzone. |

La forma segue il genere. **Deep e Chill** si sviluppano con parti più distese; **Jackin'** ha break brevi e ripartenze; **Garage & UK** alterna due drop e un taglio; **Soulful e Gospel** lavorano su risposte e riprese; **Afro House** si regge su tom sincopati e bongos sopra una cassa costante, con vamp minori, e ogni brano ha la sua figura di clap e snare; **Latin House** suona clave, cowbell, timbales e un montuno di piano con accordi più luminosi che cambiano ogni battuta; **Funky & Disco** alterna strofe e ritornelli.

I BPM sono scelti nel range del genere: Soulful 118–125, Deep 115–125, Garage & UK 130–135, Afro House 116–124, Latin House 120–127. Il controllo tempo usa normalmente il range dello stile scelto; con un brano IA a tempo libero il range diventa 30–300 BPM. Le categorie Neo Soul / Broken e Chill / Pads mantengono un carattere da warm-up a BPM più bassi. La durata in secondi è `battute × 240 / BPM`.

Il groove di base resta riconoscibile fra le sezioni: cambiano interpretazione, densità e ruoli. Le sezioni automatiche seguono frasi da otto battute anche con progressioni di tre, cinque o sette accordi; il ciclo armonico continua attraverso i confini invece di ripartire sempre dal primo accordo.

### Cambiare solo quello che serve

**Rigenerazione e suono.** **GENERA BRANO** estrae una tonalità diversa, un’altra progressione e una nuova figura di basso, un tempo dentro l’intervallo del genere, densità e swing dello stile, e nuove durate di sezione in frasi da otto battute. Restano ordine e tipo delle sezioni, il genere, gli strumenti assegnati e il mix. Le clip audio e le tracce scritte a mano non bloccano più la forma: restano al loro posto nel tempo, e le clip audio continuano a corrispondere al loro audio con il nuovo tempo. Tracce o clip bloccati congelano la forma. Se una traccia o un clip bloccato contiene note armoniche (piano, basso, archi o chitarra), restano anche tonalità e progressione: sblocca quelle parti per una nuova armonia. I blocchi della batteria non impediscono il cambio armonico.

**RIGENERA TRACCIA/SEZIONE/CLIP** cambia le parti selezionate nella tonalità e progressione attuali. La rigenerazione passa ai pattern automatici e azzera i Riff seed fissi delle tracce interessate, anche se era selezionato un preset o una griglia manuale. Piano, chitarra, basso e archi ricevono anche un nuovo ruolo (protagonista, appoggio, risposta, arpeggio, accordi tenuti). Le figure di piano seguono il genere del brano: house, piano house anni '90 e dance stab tengono i loop classici, e ogni altro stile pesca il proprio riff. Gli stab degli archi si riscrivono con quella figura. Chitarra e batteria restano nel genere del brano, ognuna col proprio ritmo. I segmenti bloccati della griglia piano/basso restano. Questi parametri del pattern appartengono alla traccia; le note fuori dall’ambito selezionato restano intatte. Una traccia mantiene un motivo coerente fra le sezioni e le parti di batteria generate insieme condividono il motivo del kit. Le variazioni di basso cambiano ritmo e note dell’accordo, rispettando le note tenute e il primo attacco intonato di ogni battuta.

**APPLICA TRACCIA / APPLICA CLIP** scrive i parametri correnti senza estrarre un’altra versione o armonia. Usa APPLICA per scrivere un preset scelto, una griglia modificata o un Riff seed esplicito. NUOVO RIFF prepara un altro riff; NUOVO FEEL cambia l’umanizzazione. **RND LANE** estrae una nuova parte di batteria. Il `.fga` conserva le versioni musicali; ANNULLA ripristina note, armonia e parametri dei pattern. Il timbro si cambia da Suono, dal campione o dal plugin assegnato.

| Pulsante | Cosa cambia |
|---|---|
| **GENERA BRANO** | Nuova tonalità, tempo, progressione, figura di basso, durate da otto battute e pattern. I blocchi congelano la forma; le note armoniche bloccate conservano l’armonia. |
| **RIGENERA TRACCIA** | La traccia selezionata, lungo tutto il brano. |
| **RIGENERA SEZIONE** | La sezione selezionata, su tutte le tracce sbloccate. |
| **RIGENERA CLIP** | Soltanto la traccia selezionata in quella sezione. |
| **NUOVO ARRANGIAMENTO** | Ricostruisce la forma riutilizzando le parti MIDI esistenti, senza rigenerare le note. Prima devi sbloccare tracce e clip. |

**Spazio tra le parti (incastro).** Su ogni levare di strofa e drop suonano al massimo due parti melodiche (tastiere, chitarra, archi, lead), tre in Afro e Latin; basso, cassa e, in Afro e Latin, conga, rullante e charleston chiuso tolgono un posto, ma non si scende mai sotto due. È un tetto dichiarato, non un obiettivo: dove le parti sono due o meno l'incastro non tocca nulla. Il minimo resta due perché con uno solo la parte che tiene il levare dipenderebbe da cosa le altre hanno già ceduto, e rigenerare una sola traccia darebbe un risultato diverso dal brano intero. L’accento con cui la band chiude una frase è un gesto comune e fa eccezione. La parte che guida la sezione non cede mai i suoi attacchi.

**Tasto destro sulla sezione:** rinomina, duplica con le note, sposta, elimina, cambia durata o funzione musicale. **+ SECTION** apre un menu per scegliere la funzione della sezione da inserire dopo quella selezionata. Trascinando il bordo dell’intestazione cambi la guida, conservando clip e automazioni nella loro posizione. Per allungare la musica usa il bordo del clip, duplica le parti oppure scrivi o rigenera le note.

> Prova così: duplica il drop, cambia soltanto il basso della seconda copia, poi alleggerisci il piano. Mantieni un'idea riconoscibile e cambia chi la porta avanti.

### Automazione del volume traccia

Durante **Play**, il volume dell’inspector, il fader della traccia nel mixer e il controllo volume del pannello strumento seguono il valore effettivo **volume di base × curva**. Anche i due controlli master seguono la curva del master. Il movimento usa la posizione audio e segue salti e loop. In Stop o con la curva in bypass tornano al volume di base. Una curva al 200% può mostrare un valore oltre il normale limite di +6 dB del controllo di base.

L’aggiornamento visivo non modifica il progetto, il MIDI o la cronologia Annulla. Mentre trascini un controllo o scrivi nel suo campo numerico, la lettura automatica non lo sovrascrive. Le regolazioni manuali durante Play modificano il volume di base come variazione rispetto al valore visualizzato: la curva rimane intatta e il movimento riprende al termine del gesto. Non è una modalità di scrittura dell’automazione.

Nella vista arrangiamento, **A** nell’intestazione di ogni traccia apre la corsia volume. **AUTOMAZIONE** apre o nasconde quella della traccia selezionata. Le corsie partono nascoste e l’automazione è disattivata: il volume normale resta al fader dello strumento.

- Clic nella corsia: aggiunge un punto e attiva l’automazione; il primo clic crea anche gli estremi a volume neutro.
- Trascina un punto: cambia posizione e livello. La griglia è di un beat; **Maiusc** consente tempi liberi. Aumenta lo zoom per lavorare con precisione.
- **Alt + trascina sul segmento fra due punti**: curva la salita o la discesa; al centro resta lineare.
- Clic destro: elimina il punto, azzera la sua curva, cancella l’inviluppo oppure attiva/disattiva l’automazione.
- **ON / BYPASS** a sinistra della corsia: attiva o esclude la linea mantenendo i punti. Nasconderla con **A** non ne modifica l’ascolto. ANNULLA/RIPETI comprende le modifiche ai punti.

Il valore è un moltiplicatore del fader: 0% = silenzio, 100% = volume invariato, 200% = circa +6 dB. Fra i punti il valore cambia continuamente, anche sulle note tenute e sulle code degli effetti. Prima del primo punto e dopo l’ultimo mantiene il valore estremo. Funziona sui suoni interni, sui campioni e sui VST/AU, in riproduzione e nei WAV/MP3 di mix e singole tracce.

L’inviluppo si salva nel `.fga`, è indipendente dai BPM e dalla rigenerazione MIDI; inserendo, duplicando, eliminando o spostando sezioni anche i punti si spostano con esse. Cambiare la durata di una sezione adatta i tempi dei punti. NUOVO ARRANGIAMENTO riporta le curve delle tracce legate alle sezioni e del master nelle sezioni riutilizzate, adattandone la durata; le tracce indipendenti mantengono i tempi assoluti. I vecchi progetti si aprono con automazione spenta. La visibilità è una preferenza della sessione di lavoro e non è salvata nel progetto.

L’automazione volume **non modifica le velocity e non viene convertita in CC MIDI**: resta un controllo audio della DAW. Le dinamiche espressive dei motori originali continuano a funzionare; le rampe extra di velocity aggiunte dall’arranger per simulare un fade sono rimosse. Per portare le curve fuori dall’app esporta l’audio; il MIDI contiene le note e i CC musicali originali.

### Pan, master e parametri VST

Anche i potenziometri **Pan** seguono la curva durante Play. I controlli **Tono, Riverbero, Chorus, Pump** del suono guida e **Cutoff/Risonanza** in Studio mostrano il parametro automatizzato e tornano alle impostazioni salvate in Stop o bypass. Le finestre dei plugin ricevono le notifiche dei parametri: il loro aggiornamento grafico dipende anche dal plugin. I gesti manuali regolano il valore di base, senza scrivere punti; con un’automazione assoluta attiva (pan e parametri), la curva continua a determinare il suono finché non la modifichi o la escludi.

Premi **A** sulla traccia, il pulsante delle automazioni nel riquadro **EFFETTI**, oppure il nome della corsia. Scegli la sorgente nel menu: **Traccia e master**, **Suono**, **Strumento** o un singolo **Effetto** numerato nella catena. Cerca il parametro e fai doppio clic, oppure premi **MOSTRA AUTOMAZIONE**. Le corsie già aggiunte sono riconoscibili e vengono riutilizzate: non si creano duplicati. **Automazioni esistenti** raccoglie le curve già presenti; **Rimuovi corsia** elimina soltanto quella selezionata, con Undo. Fino a **32 corsie di parametri per traccia**, oltre a volume, pan e master. I VST/AU mostrano i parametri automatizzabili effettivamente esposti. I suoni guida offrono tono, riverbero, chorus e pump; i campioni frequenza e risonanza del filtro (l’automazione attiva il filtro senza cambiare le impostazioni salvate). Le modifiche a numero/primo tasto delle slice restano in Studio.

Disegna punti e curve come per il volume. **Pan** sposta da sinistra al centro e a destra; **Volume master** cambia l’uscita di tutto il brano. Il master è condiviso: selezionarlo da un’altra traccia mostra lo stesso inviluppo. I parametri plugin usano il loro intervallo normalizzato. Le curve si ascoltano anche negli export audio; il file MIDI non le trasporta a un altro strumento.

**Tempo master** (AUTOMAZIONE, nell’elenco Volume / Pan) è la corsia del tempo del brano, come in una DAW professionale. Senza di essa il brano suona sempre al BPM costante dell’intestazione: l’arranger non scrive né cambia mai questa corsia, solo tu. Disegna punti per cambiare il tempo in un punto (a gradino) o con una rampa tra due punti (rallentando o accelerando), da 30 a 300 BPM; il valore è mostrato in BPM e il display LCD nell’intestazione illumina **TEMPO** quando la curva è attiva. Spostando, ridimensionando o eliminando le sezioni i punti del tempo seguono la forma. Riproduzione, durata obiettivo, tempo del playhead per i plugin VST3, export WAV/MP3 e stem seguono la corsia, orologio e righello mostrano il tempo reale, l’export MIDI contiene la mappa del tempo (un evento ogni 1/16 dove cambia) e il file di testo dell’arrangiamento elenca il BPM per battuta. Il congelamento traccia (Freeze) è disabilitato — e le tracce congelate vengono scongelate automaticamente — finché la curva Tempo master è attiva. **Disattiva automazione** nel menu della corsia, o **Rimuovi corsia** in AUTOMAZIONE, torna al BPM costante. Audio importato e loop di campioni in sync restano al BPM dell’intestazione: non vengono stirati lungo un cambio di tempo.

Nel menu trovi **Automazione casuale per questa corsia/traccia**, **Blocca questa corsia** e **Scrivi automazione alla rigenerazione**. Controlla quest’ultima opzione prima di rigenerare se vuoi conservare curve scritte a mano; blocca la corsia da proteggere. I comandi sono annullabili. Per eliminare soltanto una corsia plugin scegli **Rimuovi questa corsia plugin**.

---

## 7. Ricette soulful house

| Sound | Impostazioni |
|---|---|
| **Classico deep house anni '90** | A Dorian · *Dorian Vamp i – IV* · 9ths · Close · *Classic Offbeat Stabs* · Swing 20% · Gate 40% |
| **Kerri Chandler style** | F Minor (Aeolian) · *Late Night i – VII – VI – VII* · 11ths · Wide · *Deep Chords* · Swing 30% |
| **Gospel / soulful** | Eb Major · *Gospel Lift IV – V – vi – I* · 9ths · Drop 2 · *Gospel Bounce* · Fills ogni 4 battute |
| **Funky disco house** | C Mixolydian · *Mixo Groove* · 7ths · Close · *Nile Chops* o *Funk Clav Chops* · Bass: Octaves |
| **Jazzy late night** | D Major · *Circle of 5ths vi – ii – V – I* · 11ths · Rootless · *Neo Soul Lazy* · Humanize 40% |
| **Moderno / quartale** | G Dorian · *Deep Minor i – v* · 9ths · Quartal · *Broken Beat* · Swing 15% |
| **Soulful grand** | Eb Major · *Soulful Gospel I – iii – IV – V* · 9ths · Drop 2 · Sound: *Soulful Grand* · *Soulful Sunday* · Strum 25% · Reverb 40% |
| **Piano house anni '90** | C Minor (Aeolian) · *Jackin' Minor i – iv* · 7ths · Close · Top +8va · Sound: *House Piano* · *Classic Offbeat Stabs* |
| **Organo jackin'** | G Dorian · *Deep Dorian i – ii – IV – i* · 7ths · Close · Sound: *House Organ* · *Jack Organ Pump* · Swing 40% |
| **Jackin' house** | A Minor (Aeolian) · *Jackin' Minor i – iv* · 7ths · Close · *Jackin' Stabs* o *Jack Bounce* · Swing 40% · Gate 35% · Bass: Octaves |
| **Slide gospel** | Eb Major · *Turnaround I – vi – ii – V* · 9ths + altered V · Drop 2 · Approach chord: From above · *Gospel Bounce* · Strum 20% |
| **Deep sospeso** | F Dorian · *Dorian Vamp i – IV* · Sus (9sus4) · Wide · *Deep Chords* · Reverb 40% |
| **Funk lidio dominante** | E Lydian Dominant · *Lydian Dom Funk I7#11 – II* · 9ths · Shell · *Funky Upstrokes* · Swing 30% |
| **Afro-deep scuro** | A Phrygian Dominant · *Dark Deep I – II* · 7ths · Drop 2+4 · *Deep Sway* · Gate 70% |
| **Ispirazione casuale** | 🎲 CASUALE + 🎲 NUOVO RIFF più volte, Density 30–60%, poi esporta quello che ti piace |

Applica queste impostazioni nei pannelli della traccia e usa **APPLICA TRACCIA / APPLICA CLIP**.
Poi costruisci il brano con gli esempi qui sotto.

### Soulful: piano davanti, chitarra negli spazi

1. Scegli **Soulful** e il groove, poi premi **NUOVO ARRANGIAMENTO**.
2. Nel piano parti da **Rhodes (FM)** e un giro con settime o none.
3. Ascolta la parte principale. Se è troppo piena, abbassa la densità del piano e premi **APPLICA CLIP**.
4. Lascia la chitarra in accompagnamento. Usa il suo mixer per togliere le righe che coprono il piano.
5. Blocca la parte di piano che ti piace e prova un **RIGENERA TRACCIA** sul basso.

### Deep: meno note, più spazio

1. Scegli **Deep** e genera la forma del brano.
2. Nel piano prova un registro più raccolto, gate più lungo e poche note.
3. Per il basso scegli un feel **Sub**. Lascia gli archi come sostegno e ascolta il break.
4. Duplica una parte principale e cambia soltanto una o due tracce nella ripresa.

### Jackin': groove corto e ripartenze

1. Scegli **Jackin'** o **Jackin' Piano**.
2. Parti da gate corto sul piano e un feel più swingato.
3. Nel break togli quello che serve alla ripartenza: un **RIGENERA CLIP** sul piano può bastare.
4. Tieni la cassa riconoscibile e confronta la ripartenza con il tratto precedente usando **LOOP CLIP**.

### Funky & Disco: la chitarra guida

1. Scegli **Funky & Disco** e genera il brano.
2. Attiva **CHITARRA SOLISTA** nella schermata principale.
3. Ascolta DOWN, UP, CHANK e OCTAVE nel contesto; riduci quelle che si sovrappongono troppo.
4. Prova gli archi nel ritornello e lascia più vuoto il giro precedente.
5. Controlla intro e outro: la prima e l’ultima frase ritmica lasciano spazio al mixaggio; gli strumenti entrano ed escono dentro la struttura del brano.

---

## 8. Domande frequenti e problemi

**Ho cambiato tonalità, ma sento ancora gli accordi di prima**

Hai preparato una nuova tonalità, mentre i clip contengono ancora le note precedenti. Rigenera gli strumenti armonici interessati. Controlla i blocchi: una parte bloccata mantiene le proprie note.

**Non sento niente**

Controlla l’**icona altoparlante → Dispositivo audio / buffer**, l’uscita scelta, AVVIA, il livello master e MUTE/SOLO. Nel pannello della traccia premi **BUILT-IN** per ascoltare con il suono guida. Se quello funziona, controlla il campione o il VST assegnato.

**Il VST o il campione non si trova più**

Il progetto ne ricorda il percorso, ma il file può essere stato spostato o mancare su questo computer. Usa **CARICA CAMPIONE** o **CARICA VST3 / AU** per ricollegarlo. Controlla anche che il plugin abbia la stessa architettura dell'app e la sua autorizzazione d'uso. Finché uno strumento manca, l'esportazione audio ti chiede di ricollegarlo.

**Il plugin torna al preset standard quando riapro il progetto**

Segui la procedura [Salvare e verificare i preset dei plugin](#salvare-e-verificare-i-preset-dei-plugin): scegli il suono, salva anche il progetto in Arranger e riapri proprio quel file. Il comando di salvataggio dentro il plugin conserva il suo preset, ma non aggiorna da solo il `.fga`. Per la prova crea una copia, mantenendo l’originale.

**Premo ESPORTA nella codifica ma non compare il percorso**

Controlla la versione in **OPZIONI → INFO**. Dopo la codifica deve aprirsi la scelta del file o della cartella; il rendering e la sospensione dell’ascolto iniziano dopo la conferma del percorso. Se il passaggio si interrompe, annota quale finestra è rimasta aperta e la versione dell’app.

**Ho modificato delle note. Come le tengo mentre provo altro?**

Accendi **BLOCCA CLIP** per quella parte o **BLOCCA TRACCIA** per tutto lo strumento. Poi usa i pulsanti NUOVO sugli altri elementi. Puoi continuare a modificare a mano anche una parte bloccata.

**Da cosa dipende la durata?**

La forma dipende dal genere; il groove e il ciclo armonico stabiliscono lo sviluppo in frasi complete. La durata mostrata segue il brano generato. Cambiare BPM modifica la durata in minuti, senza forzare un nuovo numero di battute.

**Dove sono registrazione, automazioni e catene di effetti?**

**STUDIO → REGISTRAZIONE** offre take MIDI e audio da ingresso o master, con importazione della take e bounce della traccia. Il mixer gestisce gruppi A/B e mandate riverbero/delay; le corsie dell’arrangiamento gestiscono volume, pan, master e parametri VST/AU. Ogni traccia dispone di uno strumento e fino a otto effetti in serie, con compensazione della latenza. Anche il master ha una catena insert dedicata. Non sono disponibili insert esterni sui bus, sidechain audio esterno, editing audio distruttivo, warping delle tracce audio o registrazione delle automazioni dei controller MIDI.

**REGISTRA AUDIO è disabilitato o non entra segnale**

Configura un dispositivo audio dall’icona altoparlante. Per **Ingresso audio**, controlla dispositivo, canali e permessi del sistema; **Mix master** registra invece ciò che esce dal brano. Termina prima eventuali take MIDI o export. Se **USA TAKE AUDIO** resta disabilitato, leggi il messaggio nello Studio: può mancare audio oltre il pre-roll o il file può superare i limiti del sampler.

**Non sento la take dopo averla importata**

Le take del master partono mute per evitare un raddoppio del mix. Seleziona la nuova traccia e controlla Mute, Solo, posizione del clip e loop del brano. Il file WAV rimane sul disco anche dopo Annulla.

**Il Crash o un altro campione finisce troppo presto**

Nello Studio scegli **One-shot** per suonare fino alla fine anche con un trigger MIDI breve. In **Classico / durata nota** la durata della nota comanda il rilascio: trascina il bordo destro della nota nel piano roll. Controlla anche fine della regione e inviluppo.

**Il file MIDI non viene importato**

Usa un file MIDI con tempi in PPQ. I file SMPTE non sono supportati. L'importazione entra nel clip scelto e si ferma alla durata della sua sezione; non ricostruisce automaticamente una canzone esterna completa.

**Cosa c’è di nuovo nell’ultima versione?**
Trovi tutte le novità, versione per versione, nel [changelog](../CHANGELOG.it.md) e nella pagina
[Releases](https://github.com/wsx79/fasegroovearranger/releases).

**L’app si collega a internet o raccoglie dati?**
I motori originali lavorano sul computer. Il controllo aggiornamenti facoltativo contatta GitHub. CREA CON IA invia richiesta e contesto musicale al servizio scelto soltanto con COMPONI; audio, percorsi e stati plugin restano locali e le chiavi restano in memoria. I link esterni si aprono se li scegli. Vedi la [privacy policy](../PRIVACY.it.md).

---

## 9. Ascolta la mia musica

Fase Groove Arranger è creato da **Fabio 'Pitch' Serra**, DJ e producer. Se ti piace il sound di
questa app, ti piaceranno anche le mie produzioni:

- 🎧 **Ascolta le mie produzioni su Spotify:** [Fabio 'Pitch' Serra su Spotify](https://open.spotify.com/artist/29iQGuXML8LEw3xRp1dNRP)
- 🛒 **Scarica le mie canzoni** sui maggiori distributori digitali di musica: cerca
  **Fabio 'Pitch' Serra**.

Grazie per l'ascolto e per supportare la musica indipendente! 🎹🔥

### Crediti, supporto e privacy

**Fase Groove Arranger è di Fabio 'Pitch' Serra / FS Pitch, DJ & Producer.**

[Ascolta Fabio 'Pitch' Serra su Spotify](https://open.spotify.com/artist/29iQGuXML8LEw3xRp1dNRP)

[Offrimi un caffè su Ko-fi](https://ko-fi.com/fabios1979)

[Supporta il progetto con PayPal](https://paypal.me/fabios79)

Assistenza allo sviluppo: **Claude (Anthropic)** e **Codex (OpenAI)**, AI coding assistants. Crediti, licenze e privacy si aprono da **OPZIONI**.

[Codice sorgente e famiglia Fase Groove](https://github.com/wsx79/fasegroovearranger)

L'app è gratuita e open source, **GNU AGPL v3 o successiva**. Usa JUCE e il carattere Inter. I motori originali funzionano offline, senza analytics o caricamenti automatici. CREA CON IA è facoltativo e invia il contesto musicale dichiarato al servizio scelto. I collegamenti esterni aprono il browser soltanto se li scegli. Campioni e VST personali mantengono le proprie licenze e condizioni; i dettagli sono in Privacy e Licenze, incluse nel pacchetto.


## Selezione, griglia e memoria dell’interfaccia

Nel piano roll, **Seleziona** permette di scegliere un gruppo di note. Play (o Spazio) riproduce soltanto quelle note e si arresta alla fine della selezione. Con Loop attivo ripete la selezione, senza modificare clip, mute, solo o locatori del progetto. Senza note selezionate resta disponibile la normale riproduzione del progetto; il pulsante di ascolto del clip mantiene la sua funzione. **+12 / −12** conservano la selezione anche dopo clic ripetuti.

La **Griglia** sopra le tracce regola l’aggancio degli spostamenti e dei bordi dei clip e dei locatori del loop: 1 battuta = 4 beat, 1 beat = un quarto in 4/4. Spegni **SNAP** per il posizionamento libero; Maiusc fa il contrario di SNAP durante il trascinamento. Non quantizza le note già scritte: per quello usa Quantizza nel piano roll.

Alla chiusura vengono conservati visibilità di mixer e inspector, dimensioni dei pannelli, zoom e stato della finestra. La X accanto a Schermo intero chiude l’app con il normale controllo delle modifiche non salvate. Il nome/logo Fase Groove Arranger apre i crediti; al primo avvio viene mostrata Info con l’invito a sostenere il progetto.

## Intonazione e mappa del campione

Clicca sul riquadro Intonazione per alternare **ultima nota**, **media nel tempo** e **nota dominante**. La media è calcolata sulle letture stabili e mostra anche la nota più frequente. Le statistiche appartengono al campione e alla traccia correnti e si azzerano quando cambia la sorgente monitorata. Rumore, transienti e polifonia possono non dare una nota stabile.

Il pulsante **Note**, accanto a Intonazione, mostra una mappa stimata di note e accordi sulla forma d’onda originale; un secondo clic la nasconde. L’analisi avviene in background: non cambia il campione, le slice o il MIDI. È un aiuto visivo indicativo, non una trascrizione MIDI o una garanzia di riconoscimento degli accordi; nei campioni lunghi la risoluzione temporale è più grossolana. Il browser Campioni aperto dall’icona in alto ha una propria X nella testata. La X interna di Studio chiude la finestra anche quando la barra di sistema non è visibile.

## Automazioni ed effetti master

Clicca **Automazione** per aprire la finestra di scelta: al suo interno **Traccia** (predefinito) mostra la corsia della traccia selezionata e **Tutto** le corsie di tutte le tracce. **Nascondi automazione** richiude le corsie. La scelta resta nella finestra, senza pulsanti aggiuntivi nella barra principale. La finestra di scelta dei parametri ha una X di chiusura. Il menu Progressione riporta il preset riconosciuto dalla successione armonica corrente; una successione personalizzata non viene etichettata con un nome di preset errato.

**Effetti** sul master del mixer, oppure accanto a Bus e mandate nella barra inferiore quando il mixer è chiuso, apre la catena insert del master. Puoi aggiungere più VST3/AU, aprire i loro editor, rinominare, riordinare, bypassare e rimuovere gli effetti. Catena e stato dei plugin vengono salvati nel progetto e ripristinati alla riapertura. Il mix completo esportato passa dagli insert master; gli stem individuali restano privi degli insert master.

## Techno ed electro house: lead e parti d’appoggio

Solo per **Techno** ed **Electro House**, il lead usa motivi ripetibili di poche note, con risposte nella frase e registri contenuti. Piano e chitarra possono fornire stabs, intervalli e parti d’appoggio sparse. I loro nomi indicano il generatore MIDI: **personalizza queste parti con sintetizzatori o suoni esterni adeguati al genere**. I suoni interni sono guide d’ascolto. Gli altri generi e le parti ritmiche restano invariati.

Electro House usa la scala **minore naturale (Eolio)**, otto progressioni e cambi ogni una o due battute. Gli stabs sono triadi con raddoppio all’ottava, in controtempo o con figure sincopate nel drop; le inversioni limitano i salti tra gli accordi. Il lead collega i motivi di due battute scegliendo l’ottava più vicina e usa settime e none come colori sui tempi deboli.

Techno alterna Dorico, Eolio e Frigio, droni sulla tonica e vamp di due accordi. Gli stabs passano da quinte sparse a ottave, accordi di settima o sospesi nelle sezioni più piene. Per il suono interno, un’automazione Timbro apre il build se non esiste una corsia manuale e la traccia è libera; con un synth esterno assegna il filtro ai suoi parametri. **Random Chords** conserva gli accordi cromatici manuali e usa il pool del genere per le altre posizioni. I progetti salvati mantengono le note esistenti finché non rigeneri. UK Garage parte da un’armonia minore; le successive rigenerazioni conservano il vocabolario più ampio.

Nelle risposte di CREA CON IA, le code delle note oltre il bordo del pattern vengono accorciate. Se il modello scrive più note Lead simultanee, viene conservata la voce più forte (a parità di intensità, la più alta) e le sovrapposizioni vengono accorciate; il riepilogo segnala gli adattamenti. Errori di struttura, tracce non abilitate e note MIDI fuori intervallo continuano a essere rifiutati.

Gli accordi cromatici automatici restano rigenerabili con **Random Chords** ripetuti; scegliere un accordo cromatico personalizzato protegge quella posizione. Scegliere un preset di progressione azzera queste protezioni manuali. I progetti salvati prima della 0.31.11 non distinguevano le due origini: gli accordi cromatici vengono conservati come manuali. Riseleziona un preset per ottenere una progressione liberamente rigenerabile.

Il Tone Techno interno generato segue la struttura corrente quando rigeneri il brano, anche con automazione casuale disattivata. Cambiare genere rimuove quella corsia generata. I blocchi di traccia, clip e corsia la proteggono; modificarne direttamente punti, bypass o casualizzazione la rende manuale. Le corsie Tone dell’utente vengono conservate. I vecchi progetti non memorizzano questa origine: per adottare l’inviluppo aggiornabile, elimina la vecchia corsia Tone e rigenera un brano Techno. I generatori elettronici partono da Close/triadi; le inversioni e il movimento delle voci udibili nelle sezioni dipendono dai pattern dedicati al genere.

I checkpoint strutturali di Annulla rileggono l’ultimo editor plugin visibile attivo, incluse le modifiche senza notifiche JUCE. Anche la perdita del focus segnala lo stato da aggiornare. Le altre istanze mantengono la cache; i gesti del mixer evitano queste letture e il salvataggio esplicito rilegge tutti gli stati. Il ripiego è verificato con il plugin nativo di test; la compatibilità degli editor nativi Serum/Vital richiede ancora prove con quei prodotti.

## Coerenza armonica e nomi delle tonalità MIDI

**Un brano sviluppa la sua armonia.** GENERA BRANO dà al drop (il ritornello) una sua frase, scelta tra i giri del genere e altri nella stessa scala, nella stessa tonalità e con partenza sulla tonica. In un brano su tre la frase è lunga il doppio: i primi due accordi tornano e il finale cambia. Un drop successivo ne prende un’altra, in molti brani con gli stessi due accordi d’apertura. Gli accordi non durano sempre una battuta: il primo può tenerne due, uno lungo può appoggiarsi su uno corto, l’ultima battuta può averne due. In alcuni brani la strofa sta su due accordi lunghi e il ritornello si muove al doppio; il breakdown prende due accordi del drop a metà velocità; il build-up arriva alla dominante (V maggiore, anche in minore) per una strada scelta brano per brano: due accordi, il giro della main che alla fine si apre, un accordo diverso prima della dominante oppure quattro accordi che salgono. Un secondo build-up ne prende un’altra. Il basso tiene la quinta della tonalità; dove stonerebbe con l’accordo aspetta sulla tonica. Deep House, Afro House e Chill tengono il giro della main anche nel drop (cambiano solo breakdown e build-up); Techno ed Electro tengono un solo giro. Questi accordi di sezione sono automatici: un nuovo brano li rinnova, quelli che modifichi in una sezione restano tuoi.

**Parti che suonano come una band.** Dopo la generazione l’arranger inoltre:
- tiene il basso su note dell’accordo (fondamentale, terza, quinta, settima) sui tempi 1 e 3, e sul 2 e sul 4 quando una nota tenuta cadrebbe a un semitono dalla fondamentale; le note cromatiche di avvicinamento sui sedicesimi deboli restano;
- sposta di un’ottava una nota di archi o chitarra che cadrebbe a una seconda o nona minore da una nota di piano o lead (o la toglie dall’accordo);
- tiene piano, archi e chitarra fuori dal registro del basso mentre il basso suona (niente sotto la nota del basso, niente archi o chitarra sotto il Mi3);
- riporta il motivo della lead: in ogni frase di 8 battute la terza coppia di battute riprende ritmo e profilo della prima e la quarta della seconda, adattate agli accordi, con l’ultima nota che risolve su una nota dell’accordo (A B A′ B′);
- fa suonare piano, archi e lead "in tasca": ogni parte mantiene il proprio posizionamento (indietro, avanti, swing) entro circa 6 ms invece di disperdersi, e la dinamica della lead segue la frase;
- nei brani con drop alleggerisce la band (non la batteria) nelle parti main, così il drop è la sezione più piena;
- fuori dai drop dà a piano e chitarra due ruoli: quando la chitarra è fitta (3 pennate a battuta o più), una pennata ogni due sullo stesso sedicesimo di un accordo del piano viene tolta (al massimo un terzo), così si rispondono.

**La forma segue il genere.** La forma di un nuovo brano è costruita come in questi generi: Afro House e Deep House passano dall’intro al groove (il breakdown arriva dopo); ogni drop è preparato da un build-up (le ultime 8 battute di una sezione precedente di almeno 16, oppure un breakdown di 8 trasformato in build-up; di solito si ferma prima del drop, uno su otto entra diretto), tranne in Neo Soul e Chill (forme canzone) e negli stili jackin (da groove a groove); un’intro entra direttamente nel groove e un drop che segue un drop lo prosegue. Ogni brano ha almeno due drop: l’hook torna dopo una ripresa della strofa o un secondo break. Una forma scritta da te resta com’è.


Chitarra/lead generati e lane chitarra inserite a mano usano lo stesso adattatore degli accordi. Settime minori-maggiori, settime diminuite e dominanti con nona minore supportate conservano la loro qualità; una dominante con palette 7ths non acquisisce una nona minore solo perché inserita a mano. Il vocabolario più ridotto di chitarra/lead può ancora omettere estensioni superiori non supportate.

Le progressioni IA contengono 1–8 elementi, ciascuno un grado da zero: 0 è la tonica, 6 il settimo grado. Una progressione valida senza lo zero conserva la numerazione. Indici invalidi vengono rifiutati con l’intervallo nell’errore; non sono limitati né interpretati automaticamente come numerazione da uno.

Selettore di tonalità, nomi dei file e firme MIDI usano grafie coerenti, comprese Sol♭ maggiore e Mi♭ minore. La firma standard MIDI codifica solo maggiore/minore: i modi conservano la firma genitore e un evento testuale leggibile riporta tonica e modo effettivi. Minore naturale, armonica e melodica conservano il flag minore. Le note già salvate cambiano soltanto quando rigeneri o le modifichi.

L’icona dei progetti .fga è un foglio bianco con angolo ripiegato e il logo Arranger al centro, per distinguerli dall’applicazione. L’installer Windows registra l’icona dedicata; il bundle macOS la include nella dichiarazione del tipo di documento.


In fullscreen restano disponibili **Opzioni** e la **X** per uscire. Il bordo della sorgente sonora indica se la traccia usa Suono guida, Campione o VST/AU; puoi premere nuovamente il pulsante per scegliere un altro suono. La freccia con ingressi convergenti apre **Bus e mandate**.

L’avvio mostra una schermata di caricamento. Aprendo un progetto, una barra indica quanti plugin sono stati ripristinati; l’indicazione si chiude al termine, anche in caso di plugin mancanti. Un plugin che blocca temporaneamente il proprio caricamento può sospendere l’aggiornamento visivo.

In **Studio**, l’ascolto singolo termina automaticamente e permette di ripremere **Ascolta campione**. **Note**, **Inviluppo ampiezza** e **Ripeti ascolto** conservano la scelta anche cambiando strumento o riaprendo l’app. I parametri sonori restano propri della traccia. La finestra si ridimensiona tramite bordi e angolo inferiore; chiuderla e riaprirla ripristina la dimensione standard.

I nuovi arrangiamenti e le rigenerazioni sviluppano le sezioni Main e Drop successive con dinamiche più presenti e, nei generi non elettronici, più risposte di chitarra e percussioni. Kick e basso mantengono la loro base. Pattern utente e parti bloccate sono rispettati; intro e outro mantengono il loro ruolo nel mix. Le note dei progetti esistenti restano memorizzate finché non rigeneri.

### Automazione degli insert di ritorni e master (0.57.12)

Apri FX sul master o la catena del ritorno A/B in Bus & Send. Premi Automazione, scegli l’insert e il parametro e mostra la corsia. Si riutilizza la corsia della traccia selezionata: il titolo indica esplicitamente **Master / effetto / parametro** o **Ritorno A/B / effetto / parametro**; non cambia la destinazione della traccia. Aggiungi e trascina i punti come nelle altre automazioni; bypass, curve e Annulla/Ripeti funzionano nello stesso modo. Per tornare all’automazione della traccia usa il suo selettore Automazione.

I nuovi dati sono opzionali nel formato 7. I vecchi progetti restano leggibili; per conservare queste automazioni e i nuovi flag dei loop usa 0.57.12 o successiva e salva una copia prima di aprire con versioni precedenti. I keyswitch storici privi di metadati non vengono eliminati per tentativi: potrebbero essere note musicali reali.

I numeri degli insert indicano l’ordine della catena; le frecce e la riga del percorso mostrano gruppo, master e mandate attive. Il freeze usa il budget RAM condiviso dei campioni e può essere rifiutato se non resta memoria sufficiente.
