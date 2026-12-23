# Laboratorio dei brani

`fga_song_lab` si compila con i test (`tests/SongLab.cpp`). Serve a due cose: ascoltare le scelte di GENERA BRANO senza sapere quale versione si sente, e leggere i numeri della scelta stile per stile. Usa lo stesso codice dell’app.

## Preparare un ascolto

```
fga_song_lab make ascolto --genre 2 --rounds 3 --seed 41
fga_song_lab make ascolto-mio --project mio-brano.fga --rounds 3
```

Senza `--genre` prepara tutti e 16 gli stili (0 Piano House … 15 Latin House). `--vocals` lascia posto a un cantante, con frasi di lunghezza variabile come in un progetto nuovo dell’app; `--phrase 0` torna alle battute fisse 1-2 ogni 4 (0-4, come nel menu di VOCE PRESENTE). Ogni giro è una pressione di GENERA BRANO: il giro seguente parte dal brano scelto in quello prima e ricorda gli ultimi otto, come nell’app.

Per ogni giro ci sono fino a tre versioni, in ordine casuale e senza doppioni:

- **diretta**: il seme estratto, scritto senza alcuna scelta;
- **scelta**: quella che l’app terrebbe;
- **seconda**: la prima delle altre.

La cartella contiene i progetti `.fga` (già in loop sul groove) e i `.mid`, `leggimi.txt` con le battute da ascoltare e la domanda dello stile, due schede da compilare (`scheda.csv` per l’ascolto, `lavoro.csv` per il tempo) e `chiave.txt`, che si apre solo alla fine.

`stato/candidati.csv` elenca le sei versioni di ogni giro: punteggio, novità, dove è stato trovato l’hook, prima battuta del drop libera per il lead, difetti. Un difetto segnato `dal progetto` viene da una parte bloccata e non pesa. Se nessuna versione è pulita, la chiave lo dice e resta la meno difettosa.

### Confrontare due versioni del programma

Prepara una sessione con la versione precedente, poi con quella nuova usando gli stessi `--seed`, `--genre` e `--rounds`:

```
fga_song_lab make prima --genre 1 --rounds 4 --seed 41                                  (versione precedente)
fga_song_lab make isolati --genre 1 --rounds 4 --seed 41 --rival prima --isolated       (versione nuova)
fga_song_lab make studio  --genre 1 --rounds 4 --seed 41 --rival prima
```

La `precedente` è il brano che quella versione ha scritto davvero, non una nuova scrittura dal seme. La sessione contiene soltanto i giri in cui le due tengono brani diversi. Se un file della sessione precedente è stato toccato, il confronto non parte.

Sono due domande diverse, e i risultati restano separati:

- **`--isolated`, per capire la causa.** Ogni giro riparte dallo stesso progetto e dagli stessi brani precedenti della vecchia versione. Conta solo la modifica.
- **senza `--isolated`, per l’uso in studio.** Dopo il primo giro ogni versione prosegue dal proprio brano, con la propria memoria. `reveal` aggiunge la varietà ottenuta da ciascuna.

`--isolated` senza `--rival` rende ogni giro indipendente dagli altri. `--rival FILE` accetta ancora un elenco di giri e semi (`01 1234567`), ma riscrive i brani con il motore attuale: usalo solo quando è cambiata la scelta e non la scrittura.

## Ascoltare

1. Stessi suoni e stesso volume per tutte le versioni.
2. Prima il groove, poi l’ultimo break con il suo ritorno, alla fine il brano intero per lo sviluppo.
3. In `scheda.csv` scrivi la lettera preferita oppure `pari`, poi battuta, strumento e motivo.
4. In `lavoro.csv` c’è una riga per ogni versione. Scrivi quante battute hai riscritto e quanti minuti veri ci hai messo, anche per la versione scartata e anche nei pareggi. Scrivi `0` solo se non c’era niente da fare; se non hai misurato, lascia vuoto.
5. `fga_song_lab reveal ascolto` conta le preferenze per stile e per ascolto. La chiave resta chiusa finché ogni giro non ha le sue tre risposte, una volta sola, con una lettera di quel giro o `pari`; le righe da correggere sono elencate.

Il lavoro si confronta a coppie, nello stesso giro: quante battute e quanti minuti chiede in più l’altra versione rispetto alla `scelta`. Entrano solo le coppie misurate per intero, e il risultato dice sempre quante sono su quante (`casi completi 3 su 4`). I pareggi hanno una riga loro. Un campo vuoto non chiude la chiave e non vale zero.

La domanda è una per stile, sul suo punto più delicato. Una preferenza vale quando ritorna su altri semi: un solo giro non basta per cambiare i pesi.

## Riscrivere una sessione

`stato/` conserva per ogni giro il progetto di partenza, il seme, l’ordine delle sei versioni e quella tenuta. `stato/versioni.csv` ha, per ogni brano consegnato, il motore che l’ha scritto e l’impronta del suo `.mid` e del suo `.fga`. `fga_song_lab replay ascolto` riscrive tutto, controlla ogni nota, il tempo e gli eventi MIDI, e rilegge i file consegnati; dice quale giro non torna e a quale livello. La `precedente` si riscrive solo quando il suo motore è quello attuale, altrimenti si controlla sulle impronte. Dopo una modifica al motore è normale che non torni: si prepara una sessione nuova con lo stesso `--seed` e si confrontano le due.

## I numeri della scelta

```
fga_song_lab calibrate --songs 6 --base 9000
```

Per ogni stile: punteggio medio delle sei versioni e di quella tenuta, distanza dai brani prima, difetti, versioni senza hook, giri senza versioni pulite, brani che APPLICA lascia identici, tipo di hook (riff, frase aperta, linea cantata) prima e dopo la scelta, e ciascuna lettura prima e dopo. La cronologia parte dal progetto aperto, come nell’app. Usa una `--base` mai usata per regolare i pesi. Se la scelta sposta sempre lo stesso tipo di hook, i pesi di quello stile sono sbilanciati.

I difetti e i gusti stanno in `Source/core/SongChoice.cpp`: un difetto esclude una versione, un gusto la pesa secondo lo stile e il carattere del brano.
